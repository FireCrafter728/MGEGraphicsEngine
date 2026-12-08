#include <defs.hpp>
#include <game.hpp>

#include <print>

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
	case WM_SIZE:
	{
		if (wParam == SIZE_MINIMIZED) return 0;

		uint32_t width = LOWORD(lParam);
		uint32_t height = HIWORD(lParam);

		if (width != 0 && height != 0)
		{
			gCtx->pendingSize = { width, height };
			
			if (!gCtx->currentlyResizing) gCtx->resizePending = true;
		}

		return 0;
	}
	case WM_ENTERSIZEMOVE:
	{
		gCtx->currentlyResizing = true;
		return 0;
	}
	case WM_EXITSIZEMOVE:
	{
		gCtx->currentlyResizing = false;
		
		RECT rc = {};
		if (GetClientRect(hWnd, &rc))
		{
			gCtx->pendingSize = { static_cast<uint32_t>(rc.right - rc.left), static_cast<uint32_t>(rc.bottom - rc.top) };

			gCtx->resizePending = true;
		}

		return 0;
	}
	default: return DefWindowProcW(hWnd, msg, wParam, lParam);
	}

	return 0;
}

int main(int argc, char** argv)
{
	gCtx = std::make_unique<GlobalContext>();

	// Set the Graphics API to test type and version
	gCtx->TestingAPI = MGE::GRAPHICS_API_VULKAN;
	gCtx->TestingAPIMajorVersion = 1;
	gCtx->TestingAPIMinorVersion = 3;

	// Set the window API to use type

	gCtx->hInstance = GetModuleHandle(nullptr);

	WNDCLASSEXW wcexw = {};
	wcexw.cbSize = sizeof(WNDCLASSEXW);
	wcexw.style = CS_VREDRAW | CS_HREDRAW | CS_OWNDC;
	wcexw.hInstance = gCtx->hInstance;
	wcexw.lpfnWndProc = WndProc;
	wcexw.lpszClassName = L"WndClass";

	if (!RegisterClassExW(&wcexw))
	{
		std::println("Failed to register the window class");
		return -1;
	}

	gCtx->hWnd = CreateWindowExW(WS_EX_OVERLAPPEDWINDOW, L"WndClass", L"MGE - Testing window", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 768, nullptr, nullptr, gCtx->hInstance, nullptr);
	if (!gCtx->hWnd)
	{
		std::println("Failed to create the window");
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
		bool forceComplete = false;
		size_t messagesProcessed = 0;
		while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageW(&msg);

			if (msg.message == WM_DESTROY) forceComplete = true;
			else if (msg.message == WM_QUIT)
			{
				gCtx->isRunning = false;
				break;
			}
			messagesProcessed++;

			if (!forceComplete && messagesProcessed >= 16) break;
			}
			if (!gCtx->isRunning) break;

		// Check if the swapchain needs to be resized
		if (gCtx->resizePending)
		{
			if (gCtx->pendingSize.x != 0 && gCtx->pendingSize.y != 0)
			{
				gCtx->resizePending = false;

				MGE::MGE_STATUS status = gCtx->engine->ResizeSwapchain(gCtx->device, gCtx->pendingSize);
				if (MGE_ERROR(status))
				{
					std::println("Failed to execute gCtx->engine->ResizeSwapchain, status: 0x{:X}({})", status, gCtx->engine->ConvertStatusToStr(status));
					return -1;
				}
			}
		}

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