#include <defs.hpp>
#include <game.hpp>

extern std::unique_ptr<GlobalContext> gCtx;

bool CheckError(MGE::MGE_STATUS status, std::string funcName)
{
	if (MGE_ERROR(status))
	{
		std::println("Failed to execute {}, status: 0x{:X}({})", funcName, status, gCtx->engine->ConvertStatusToStr(status));
		return false;
	}

	return true;
}

bool Game::Initialize()
{
	// Initialize the MGE Engine
	gCtx->engine = std::make_shared<MGE::MGEEngine>();

	MGE::MGEInitDesc initDesc = {};

	initDesc.graphicsAPI = gCtx->TestingAPI;
	initDesc.APIMajorVersion = gCtx->TestingAPIMajorVersion;
	initDesc.APIMinorVersion = gCtx->TestingAPIMinorVersion;
	initDesc.windowAPI = MGE::WINDOW_API_WIN32;
	initDesc.win32Params.hInstance = gCtx->hInstance;
	initDesc.win32Params.windowHandle = gCtx->hWnd;
	initDesc.enableDebugLayers = true;
	initDesc.debugOutput = stdout;
	initDesc.surfaceProps.surfaceFormat = MGE::MGE_FORMAT_R8G8B8A8_UNORM;
	initDesc.surfaceProps.surfaceResolution = { 1280, 768 };
	initDesc.surfaceProps.swapchainBufferCount = 2;
	initDesc.surfaceProps.useDepthBuffer = true;
	initDesc.surfaceProps.depthBufferFormat = MGE::MGE_FORMAT_D32_FLOAT_S8_UINT;
	initDesc.surfaceProps.depthBufferClearValue = 1.0f;
	initDesc.surfaceProps.presentMode = MGE::PRESENT_MODE_FIFO;

	gCtx->device = nullptr;

	std::string graphicsAPIStr;
	bool featureLevel = false;
	switch (gCtx->TestingAPI)
	{
	case MGE::GRAPHICS_API_OPENGL: graphicsAPIStr = "OpenGL"; featureLevel = false; break;
	case MGE::GRAPHICS_API_DIRECTX11: graphicsAPIStr = "DirectX11"; featureLevel = true; break;
	case MGE::GRAPHICS_API_DIRECTX12: graphicsAPIStr = "DirectX12"; featureLevel = true; break;
	case MGE::GRAPHICS_API_VULKAN: graphicsAPIStr = "Vulkan"; featureLevel = false; break;
	};

	std::println("\x1b[91m[MGE-TESTS] [INFO]\x1b[0m: \x1b[96mInitializing MGE Graphics Device using the {} graphics API {} {}{}{}\x1b[0m", graphicsAPIStr, featureLevel ? "Feature Level" : "Version", gCtx->TestingAPIMajorVersion, featureLevel ? "_" : ".", gCtx->TestingAPIMinorVersion);

	if (!CheckError(gCtx->engine->InitializeDevice(&initDesc, &gCtx->device), "gCtx->engine->InitializeDevice(&initDesc, &gCtx->device)")) return false;

	if (!CheckError(gCtx->engine->ExecuteInitCommands(gCtx->device), "gCtx->engine->ExecuteInitCommands(gCtx->device)")) return false;

	return true;
}

bool Game::Redraw()
{
	if (!CheckError(gCtx->engine->BeginCommandBuffer(gCtx->device), "gCtx->engine->BeginCommandBuffer(gCtx->device)")) return false;
	if (!CheckError(gCtx->engine->BeginFrame(gCtx->device), "gCtx->engine->BeginFrame(gCtx->device)")) return false;

	// Render commands here...

	if (!CheckError(gCtx->engine->ClearScreen(gCtx->device, { 0, 125, 255, 0 }), "gCtx->engine->ClearScreen(gCtx->device, { 0, 125, 255, 0 })")) return false;
	if (!CheckError(gCtx->engine->ClearDepthBuffer(gCtx->device), "gCtx->engine->ClearDepthBuffer(gCtx->device)")) return false;

	// Render commands end...

	if (!CheckError(gCtx->engine->Present(gCtx->device), "gCtx->engine->Present(gCtx->device)")) return false;

	return true;
}

bool Game::Release()
{
	if (!CheckError(gCtx->engine->WaitForDeviceIdle(gCtx->device), "gCtx->engine->WaitForDeviceIdle(gCtx->device)")) return false;

	if (!CheckError(gCtx->engine->DestroyDevice(&gCtx->device), "gCtx->engine->DestroyDevice(&gCtx->device)")) return false;
	
	return true;
}
