#include <Private\Backends\OpenGLBackend.hpp>

#include <Private\Utility\Logger.hpp>

using namespace MGE;

extern HINSTANCE DLLInstance;

#pragma region OpenGL Initialization

MGE_STATUS OpenGLBackend::InitializeBackend(GraphicsDevice* device)
{
	//
	// Create a dummy Win32 window to enable the various WGL features required to create the context for the actual window.
	// A context is required to enable those features, so we create a dummy window to provide that temporary context.
	//

	WNDCLASSEXW wcexw = {};
	wcexw.cbSize = sizeof(WNDCLASSEXW);
	wcexw.hInstance = DLLInstance;
	wcexw.lpfnWndProc = DefWindowProcW;
	wcexw.style = CS_OWNDC;

	// Construct an unique class name
	wchar_t className[129];
	memset(className, '\0', sizeof(className));
	swprintf_s(className, L"MGE_Graphics_Engine:DummyWin32Window_%p", DLLInstance);
	className[128] = '\0';
	wcexw.lpszClassName = className;

	auto classId = RegisterClassExW(&wcexw);
	if (!classId) return MGE_WIN32_WINDOW_REGISTRATION_FAILED;

	// Any size for the window is appropriate, to use as low resources as possible, use a size of 1x1px

	HWND dummyWindowHandle = CreateWindowW(MAKEINTATOM(classId), L"Dummy Window For MGE Graphics Engine", WS_OVERLAPPED, 0, 0, 1, 1, NULL, NULL, DLLInstance, NULL);
	if (!dummyWindowHandle)
	{
		UnregisterClassW(MAKEINTATOM(classId), DLLInstance);
		return MGE_WIN32_WINDOW_CREATION_FAILED;
	}

	//
	// Dummy Win32 window was created, now initialize OpenGL and set it up for WGL
	//

	HDC dummyWindowCtx = GetDC(dummyWindowHandle);
	if (!dummyWindowCtx)
	{
		DestroyWindow(dummyWindowHandle);
		UnregisterClassW(MAKEINTATOM(classId), DLLInstance);
		return MGE_WIN32_GET_DEVICE_CONTEXT_FAILED;
	}

	// Describe a simple pixel format for the dummy window.
	// Note that the values can be set to whichever are valid, they don't have to represent the actual values in the surface properties, as those are just for the dummy window

	PIXELFORMATDESCRIPTOR pxFormatDesc = {};
	pxFormatDesc.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pxFormatDesc.nVersion = 1;
	pxFormatDesc.iPixelType = PFD_TYPE_RGBA;
	pxFormatDesc.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
	pxFormatDesc.iLayerType = PFD_MAIN_PLANE;
	pxFormatDesc.cColorBits = 32;
	pxFormatDesc.cAlphaBits = 8;
	pxFormatDesc.cDepthBits = 24;
	pxFormatDesc.cStencilBits = 8;

	int pixelFormat = ChoosePixelFormat(dummyWindowCtx, &pxFormatDesc);
	if (!pixelFormat)
	{
		ReleaseDC(dummyWindowHandle, dummyWindowCtx);
		DestroyWindow(dummyWindowHandle);
		UnregisterClassW(MAKEINTATOM(classId), DLLInstance);
		return MGE_OPENGL_CHOOSE_PIXEL_FORMAT_FAILED;
	}
	if (!SetPixelFormat(dummyWindowCtx, pixelFormat, &pxFormatDesc))
	{
		ReleaseDC(dummyWindowHandle, dummyWindowCtx);
		DestroyWindow(dummyWindowHandle);
		UnregisterClassW(MAKEINTATOM(classId), DLLInstance);
		return MGE_OPENGL_SET_PIXEL_FORMAT_FAILED;
	}

	// Create the context for the dummy window and set it as current

	HGLRC dummyContext = wglCreateContext(dummyWindowCtx);
	if (!dummyContext)
	{
		ReleaseDC(dummyWindowHandle, dummyWindowCtx);
		DestroyWindow(dummyWindowHandle);
		UnregisterClassW(MAKEINTATOM(classId), DLLInstance);
		return MGE_OPENGL_WGL_CREATE_CONTEXT_FAILED;
	}

	if (!wglMakeCurrent(dummyWindowCtx, dummyContext))
	{
		wglDeleteContext(dummyContext);
		ReleaseDC(dummyWindowHandle, dummyWindowCtx);
		DestroyWindow(dummyWindowHandle);
		UnregisterClassW(MAKEINTATOM(classId), DLLInstance);
		return MGE_OPENGL_WGL_MAKE_CURRENT_FAILED;
	}

	// Load OpenGL WGL using GLAD

	if (!gladLoadWGL(dummyWindowCtx, (GLADloadfunc)wglGetProcAddress))
	{
		wglMakeCurrent(dummyWindowCtx, 0);
		wglDeleteContext(dummyContext);
		ReleaseDC(dummyWindowHandle, dummyWindowCtx);
		DestroyWindow(dummyWindowHandle);
		UnregisterClassW(MAKEINTATOM(classId), DLLInstance);
		return MGE_GLAD_LOAD_WGL_FAILED;
	}

	//
	// Now that OpenGL WGL is loaded, we can destroy the dummy OpenGL context, the Device Context and the dummy window
	//

	wglMakeCurrent(dummyWindowCtx, 0); // Unset the current context
	wglDeleteContext(dummyContext); // Destroy the OpenGL context
	ReleaseDC(dummyWindowHandle, dummyWindowCtx); // Release the Device Context
	DestroyWindow(dummyWindowHandle); // Destroy the dummy window
	UnregisterClassW(MAKEINTATOM(classId), DLLInstance); // Unregister the window class

	//
	// WGL Initialized and the Dummy window resources are now cleaned up
	// Next setup the context for the actual window and load OpenGL
	//

	//
	// Calculate the buffer bits from the rendering properties
	//

	int colorBits = 0, redBits = 0, greenBits = 0, blueBits = 0, alphaBits = 0;
	bool sRGB = false;

	switch (device->renderProps.surfaceFormat)
	{
	case MGE_FORMAT_B8G8R8A8_SRGB:
	case MGE_FORMAT_R8G8B8A8_SRGB: sRGB = true; // Intended fallthrough
	case MGE_FORMAT_B8G8R8A8_UNORM:
	case MGE_FORMAT_R8G8B8A8_UNORM:
	{
		colorBits = 32;
		redBits = greenBits = blueBits = alphaBits = 8;
		break;
	}
	default: return MGE_UNSUPPORTED_FORMAT;
	}

	int depthBits = 0, stencilBits = 0;

	if (device->renderProps.useDepthBuffer)
	{
		switch (device->renderProps.depthBufferFormat)
		{
		case MGE_FORMAT_D16_UNORM: depthBits = 16; break;
		case MGE_FORMAT_D32_FLOAT: depthBits = 32; break;
		case MGE_FORMAT_D16_UNORM_S8_UINT: depthBits = 16; stencilBits = 8; break;
		case MGE_FORMAT_D24_UNORM_S8_UINT: depthBits = 24; stencilBits = 8; break;
		case MGE_FORMAT_D32_FLOAT_S8_UINT: depthBits = 32; stencilBits = 8; break;
		default: return MGE_UNSUPPORTED_FORMAT;
		}
	}

	//
	// Set the window pixel format
	//

	// Get the Window Device Context

	windowDC = GetDC(device->hWnd);
	if (!windowDC) return MGE_WIN32_GET_DEVICE_CONTEXT_FAILED;

	// Construct the pixel attribs vector

	std::vector<int> pixelAttribs;
	pixelAttribs.reserve(32);

	pixelAttribs.push_back(WGL_DRAW_TO_WINDOW_ARB);	pixelAttribs.push_back(GL_TRUE);
	pixelAttribs.push_back(WGL_SUPPORT_OPENGL_ARB);	pixelAttribs.push_back(GL_TRUE);
	pixelAttribs.push_back(WGL_DOUBLE_BUFFER_ARB); pixelAttribs.push_back(GL_TRUE);
	pixelAttribs.push_back(WGL_ACCELERATION_ARB); pixelAttribs.push_back(WGL_FULL_ACCELERATION_ARB);
	pixelAttribs.push_back(WGL_PIXEL_TYPE_ARB); pixelAttribs.push_back(WGL_TYPE_RGBA_ARB);

	pixelAttribs.push_back(WGL_COLOR_BITS_ARB);	pixelAttribs.push_back(colorBits);
	pixelAttribs.push_back(WGL_RED_BITS_ARB); pixelAttribs.push_back(redBits);
	pixelAttribs.push_back(WGL_GREEN_BITS_ARB);	pixelAttribs.push_back(greenBits);
	pixelAttribs.push_back(WGL_BLUE_BITS_ARB); pixelAttribs.push_back(blueBits);
	pixelAttribs.push_back(WGL_ALPHA_BITS_ARB);	pixelAttribs.push_back(alphaBits);

	pixelAttribs.push_back(WGL_DEPTH_BITS_ARB);	pixelAttribs.push_back(depthBits);
	pixelAttribs.push_back(WGL_STENCIL_BITS_ARB); pixelAttribs.push_back(stencilBits);

	if (sRGB)
	{
		pixelAttribs.push_back(WGL_FRAMEBUFFER_SRGB_CAPABLE_ARB);
		pixelAttribs.push_back(GL_TRUE);
	}

	pixelAttribs.push_back(0);

	int supportedPixelFormat = 0;
	uint32_t supportedFormatCount = 0;

	if (!wglChoosePixelFormatARB(windowDC, pixelAttribs.data(), nullptr, 1, &supportedPixelFormat, &supportedFormatCount)) return MGE_OPENGL_WGL_CHOOSE_PIXEL_FORMAT_ARB_FAILED;
	if (!supportedFormatCount) return MGE_OPENGL_WGL_CHOOSE_PIXEL_FORMAT_ARB_FAILED;

	PIXELFORMATDESCRIPTOR pixelFormatDesc = {};
	if (!DescribePixelFormat(windowDC, supportedPixelFormat, sizeof(PIXELFORMATDESCRIPTOR), &pixelFormatDesc)) return MGE_OPENGL_DESCRIBE_PIXEL_FORMAT_FAILED;

	if (!SetPixelFormat(windowDC, supportedPixelFormat, &pixelFormatDesc)) return MGE_OPENGL_SET_PIXEL_FORMAT_FAILED;

	//
	// Create the Window Context
	//

	int contextAttribs[] = {
		WGL_CONTEXT_MAJOR_VERSION_ARB, static_cast<int>(device->APIMajorVersion),
		WGL_CONTEXT_MINOR_VERSION_ARB, static_cast<int>(device->APIMinorVersion),
		WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
		0
	};

	windowContext = wglCreateContextAttribsARB(windowDC, nullptr, contextAttribs);
	if (!windowContext) return MGE_OPENGL_WGL_CREATE_CONTEXT_ATTRIBS_FAILED;

	if (!wglMakeCurrent(windowDC, windowContext)) return MGE_OPENGL_WGL_MAKE_CURRENT_FAILED;

	//
	// Load OpenGL with GLAD
	//

	if (!gladLoadGL((GLADloadfunc)LoadOpenGLFunc))
	{
		wglMakeCurrent(windowDC, 0);
		return MGE_GLAD_LOAD_GL_FAILED;
	}

	// Set the viewport

	glViewport(0, 0, device->renderProps.surfaceResolution.x, device->renderProps.surfaceResolution.y);

	// Extra setup is needed if using a depth buffer
	if (device->renderProps.useDepthBuffer)
	{
		glEnable(GL_DEPTH_TEST); // Enable depth testing
		glClearDepth(device->renderProps.depthBufferClearValue); // Set the depth buffer clear value
	}

	// If using debug layers, configure them

	if (device->debugLayers && (GLAD_GL_VERSION_4_3 || GLAD_GL_KHR_debug))
	{
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);

		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);

		glDebugMessageCallback(OpenGLDebugCallback, device->debugOutput);
	}
	
	return MGE_SUCCESS;
}

MGE_STATUS OpenGLBackend::ReleaseBackend(GraphicsDevice* device)
{
	if (windowContext)
	{
		if (!wglDeleteContext(windowContext)) return MGE_OPENGL_WGL_DELETE_CONTEXT_FAILED;
		windowContext = nullptr;
	}
	if (windowDC)
	{
		ReleaseDC(device->hWnd, windowDC);
		windowDC = nullptr;
	}

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Display and Command management

MGE_STATUS OpenGLBackend::WaitForDeviceIdle(GraphicsDevice* device)
{
	glFinish();

	GLenum status = glGetError();

	if (status != GL_NO_ERROR) return MGE_OPENGL_WAIT_FOR_DEVICE_IDLE_FAILED;

	return MGE_SUCCESS;
}

MGE_STATUS OpenGLBackend::BeginCommandBuffer(GraphicsDevice*)
{
	// Nothing to do here...
	return MGE_SUCCESS;
}

MGE_STATUS OpenGLBackend::BeginFrame(GraphicsDevice*)
{
	// Nothing to do here...
	return MGE_SUCCESS;
}

MGE_STATUS OpenGLBackend::Present(GraphicsDevice* device)
{
	int syncInterval = 0;
	if (device->renderProps.presentMode == PRESENT_MODE_FIFO) syncInterval = 1;

	// Swap the swapchain buffers

	wglSwapIntervalEXT(syncInterval);

	if (!SwapBuffers(windowDC)) return MGE_WIN32_SWAP_BUFFERS_FAILED;

	return MGE_SUCCESS;
}

MGE_STATUS OpenGLBackend::ExecuteInitCommands(GraphicsDevice*)
{
	// Nothing to do here...
	return MGE_SUCCESS;
}

MGE_STATUS OpenGLBackend::ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize)
{
	glViewport(0, 0, newSize.x, newSize.y);

	// Update the surface resolution in the device render properties
	device->renderProps.surfaceResolution = { newSize.x, newSize.y };

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Rendering functions

MGE_STATUS OpenGLBackend::ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32)
{
	// Normalize the clear color
	glm::vec4 clearColorNorm = glm::vec4(clearColorRGBA32) / 255.0f;

	glClearColor(clearColorNorm.r, clearColorNorm.g, clearColorNorm.b, clearColorNorm.a);
	glClear(GL_COLOR_BUFFER_BIT);

	return MGE_SUCCESS;
}

MGE_STATUS OpenGLBackend::ClearDepthBuffer(GraphicsDevice* device)
{
	glClear(GL_DEPTH_BUFFER_BIT);
	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Utility functions

static HMODULE OpenGLModule = nullptr;

void* OpenGLBackend::LoadOpenGLFunc(const char* name)
{
	PROC proc = wglGetProcAddress(name);

	if (proc == nullptr ||
		proc == reinterpret_cast<PROC>(1) ||
		proc == reinterpret_cast<PROC>(2) ||
		proc == reinterpret_cast<PROC>(3) ||
		proc == reinterpret_cast<PROC>(-1))
	{
		if (!OpenGLModule)
			OpenGLModule = GetModuleHandleW(L"opengl32.dll");

		if (!OpenGLModule)
			return nullptr;

		proc = GetProcAddress(OpenGLModule, name);
	}

	return reinterpret_cast<void*>(proc);
}

void CALLBACK OpenGLBackend::OpenGLDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam)
{
	FILE* file = reinterpret_cast<FILE*>(const_cast<void*>(userParam));

	LogLevel logLevel = {};
	switch (severity)
	{
	case GL_DEBUG_SEVERITY_NOTIFICATION: logLevel = LOG_LEVEL_INFO; break;
	case GL_DEBUG_SEVERITY_LOW:
	case GL_DEBUG_SEVERITY_MEDIUM: logLevel = LOG_LEVEL_WARNING; break;
	case GL_DEBUG_SEVERITY_HIGH: logLevel = LOG_LEVEL_ERROR; break;
	default: logLevel = LOG_LEVEL_ERROR;
	};

	// Check the debug output location based on the ptr inside FILE*
	if (!file)
	{
		// Case 1: nullptr, means use default location
		LogString(message, logLevel, LOG_OUTPUT_TYPE_DEFAULT);
		return;
	}
	else if (file == stdout || file == stderr)
	{
		// Case 2: stdout/stderr, means use stdio. LogString decides which to use based off the severity
		LogString(message, logLevel, LOG_OUTPUT_TYPE_STDIO);
		return;
	}
	else
	{
		// Case 3: a logfile
		LogString(message, logLevel, LOG_OUTPUT_TYPE_FILE, file);
		return;
	}
}

#pragma endregion