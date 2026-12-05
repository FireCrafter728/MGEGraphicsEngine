#include <defs.hpp>
#include <game.hpp>

std::unique_ptr<GlobalContext> gCtx = nullptr;

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_DESTROY:
	{
		PostQuitMessage(0);
		return 0;
	}
	default: return DefWindowProcW(hWnd, msg, wParam, lParam);
	}

	return 0;
}

int main(int argc, char** argv)
{
	gCtx = std::make_unique<GlobalContext>();

	gCtx->TestingAPI = MGE::GRAPHICS_API_VULKAN;
	gCtx->TestingAPIMajorVersion = 1;
	gCtx->TestingAPIMinorVersion = 3;

	gCtx->hInstance = GetModuleHandle(nullptr);

	WNDCLASSEXW wcexw = {};
	wcexw.cbSize = sizeof(WNDCLASSEXW);
	wcexw.style = CS_VREDRAW | CS_HREDRAW | CS_OWNDC;
	wcexw.hInstance = gCtx->hInstance;
	wcexw.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wcexw.lpfnWndProc = WndProc;
	wcexw.lpszClassName = L"WndClass";

	if (!RegisterClassExW(&wcexw))
	{
		std::println("Failed to register window class");
		return -1;
	}

	gCtx->hWnd = CreateWindowExW(WS_EX_OVERLAPPEDWINDOW, L"WndClass", L"MGE - Testing window", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 768, nullptr, nullptr, gCtx->hInstance, nullptr);
	if (!gCtx->hWnd)
	{
		std::println("Failed to create window");
		return -1;
	}

	std::shared_ptr<Game> game = std::make_shared<Game>();
	if (!game->Initialize()) return -1;
		
	UpdateWindow(gCtx->hWnd);
	ShowWindow(gCtx->hWnd, SW_SHOW);

	gCtx->isRunning = true;
	using SC = std::chrono::steady_clock;

	SC::time_point previousTime = SC::now();
	SC::time_point currentTime;

	std::chrono::duration<double> redrawAccumulator(0.0);
	std::chrono::duration<double> redrawInterval = std::chrono::duration<double>(1.0 / 120);

	MSG msg = {};
	while (gCtx->isRunning)
	{
		int count = 0;
		while (count++ < 5 && PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageW(&msg);

			if (msg.message == WM_QUIT)
			{
				gCtx->isRunning = false;
				break;
			}
		}
		if (!gCtx->isRunning) break;

		currentTime = SC::now();
		const std::chrono::duration<double> deltaTime = currentTime - previousTime;
		previousTime = currentTime;

		redrawAccumulator += deltaTime;

		while (redrawAccumulator >= redrawInterval)
		{
			if (!game->Redraw()) return -1;
			redrawAccumulator -= redrawInterval;
		}
	}

	if (!game->Release()) return -1;

	return (int)msg.wParam;
}