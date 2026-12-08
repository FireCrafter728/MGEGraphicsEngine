#include <MGE\MGEEngine.hpp>

#include <Private\Backends\OpenGLBackend.hpp>
#include <Private\Backends\VulkanBackend.hpp>
#include <Private\Backends\DirectX11Backend.hpp>
#include <Private\Backends\DirectX12Backend.hpp>

using namespace MGE;

MGE_STATUS MGEEngine::InitializeDevice(const MGEInitDesc* initDesc, GraphicsDevice** graphicsDeviceOut)
{
	if (!graphicsDeviceOut) return MGE_INVALID_PARAMETER;
	*graphicsDeviceOut = nullptr;

	if (!initDesc) return MGE_INVALID_PARAMETER;

	// Allocate memory for the graphics device
	*graphicsDeviceOut = reinterpret_cast<GraphicsDevice*>(calloc(1, sizeof(GraphicsDevice)));
	if (!(*graphicsDeviceOut)) return MGE_MEMORY_ALLOC_FAILED;

	new(*graphicsDeviceOut) GraphicsDevice(); // Default-construct the Graphics Device using placement-new

	GraphicsDevice* device = *graphicsDeviceOut;

	// Fill the data inside the graphics device

	device->graphicsAPI = initDesc->graphicsAPI;
	device->APIMajorVersion = initDesc->APIMajorVersion;
	device->APIMinorVersion = initDesc->APIMinorVersion;

	// Validate the major/minor versions
	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL:
	{
		// Supported OpenGL versions: 3.0-3.3 and 4.0-4.6
		if (device->APIMajorVersion == 3)
		{
			if (device->APIMinorVersion > 3)
			{
				DestroyDevice(&device);
				return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
			}
		}
		else if (device->APIMajorVersion == 4)
		{
			if (device->APIMinorVersion > 6)
			{
				DestroyDevice(&device);
				return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
			}
		}
		else
		{
			DestroyDevice(&device);
			return MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION;
		}
		break;
	}
	case GRAPHICS_API_VULKAN:
	{
		// Supported Vulkan versions: 1.0-1.4
		if (device->APIMajorVersion != 1)
		{
			DestroyDevice(&device);
			return MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION;
		}

		if (device->APIMinorVersion > 4)
		{
			DestroyDevice(&device);
			return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
		}
		break;
	}
	case GRAPHICS_API_DIRECTX11:
	{
		// Supported DX11 feature levels: 11_0, 11_1, 12_0 and 12_1
		if (device->APIMajorVersion != 11 && device->APIMajorVersion != 12)
		{
			DestroyDevice(&device);
			return MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION;
		}
		if (device->APIMinorVersion > 1)
		{
			DestroyDevice(&device);
			return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
		}
		break;
	}
	case GRAPHICS_API_DIRECTX12:
	{
		// Supported DX12 feature levels: 11_0, 11_1, 12_0, 12_1 and 12_2

		switch (device->APIMajorVersion)
		{
		case 11:
		{
			if (device->APIMinorVersion > 1)
			{
				DestroyDevice(&device);
				return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
			}
			break;
		}
		case 12:
		{
			if (device->APIMinorVersion > 2)
			{
				DestroyDevice(&device);
				return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
			}
			break;
		}
		default:
		{
			DestroyDevice(&device);
			return MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION;
		}
		};
		break;
	}
	};

	// Validate the Win32 parameters and store them

	if (!initDesc->hInstance || !initDesc->hWnd)
	{
		DestroyDevice(&device);
		return MGE_INVALID_PARAMETER;
	}

	device->hInstance = initDesc->hInstance;
	device->hWnd = initDesc->hWnd;

	// Store the debug layer information
	device->debugLayers = initDesc->enableDebugLayers;
	device->debugOutput = initDesc->debugOutput; // Do not validate if it's nullptr, as for some backends nullptr means use the default logging mechanizm

	// Store rendering properties
	device->renderProps = initDesc->renderProps;

	// Verify that the present mode is supported by the graphics API
	switch (device->renderProps.presentMode)
	{
	case PRESENT_MODE_MAILBOX:
	case PRESENT_MODE_FIFO_RELAXED:
	{
		if (device->graphicsAPI != GRAPHICS_API_VULKAN) return MGE_UNSUPPORTED_PRESENT_MODE;
		break;
	}
	case PRESENT_MODE_UNKNOWN: return MGE_UNSUPPORTED_PRESENT_MODE;
	default: break;
	}

	// Verify the swapchain framebuffer count and the frames in flight variables

	if (device->renderProps.swapchainBufferCount < 2) return MGE_INVALID_SWAPCHAIN_FRAMEBUFFER_COUNT;
	if (device->renderProps.framesInFlight == 0) return MGE_INVALID_FRAMES_IN_FLIGHT_COUNT;

	// Allocate memory and execute the initialization for the Graphics Backend
	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL:
	{
		device->backendPtr = calloc(1, sizeof(OpenGLBackend));
		if (!device->backendPtr)
		{
			DestroyDevice(&device);
			return MGE_MEMORY_ALLOC_FAILED;
		}

		new(device->backendPtr) OpenGLBackend();

		MGE_STATUS status = reinterpret_cast<OpenGLBackend*>(device->backendPtr)->InitializeBackend(device);
		if (MGE_ERROR(status))
		{
			DestroyDevice(&device);
			return status;
		}

		break;
	}
	case GRAPHICS_API_VULKAN:
	{
		device->backendPtr = calloc(1, sizeof(VulkanBackend));
		if (!device->backendPtr)
		{
			DestroyDevice(&device);
			return MGE_MEMORY_ALLOC_FAILED;
		}

		new(device->backendPtr) VulkanBackend();

		MGE_STATUS status = reinterpret_cast<VulkanBackend*>(device->backendPtr)->InitializeBackend(device);
		if (MGE_ERROR(status))
		{
			DestroyDevice(&device);
			return status;
		}

		break;
	}
	case GRAPHICS_API_DIRECTX11:
	{
		device->backendPtr = calloc(1, sizeof(DirectX11Backend));
		if (!device->backendPtr)
		{
			DestroyDevice(&device);
			return MGE_MEMORY_ALLOC_FAILED;
		}

		new(device->backendPtr) DirectX11Backend();

		MGE_STATUS status = reinterpret_cast<DirectX11Backend*>(device->backendPtr)->InitializeBackend(device);
		if (MGE_ERROR(status))
		{
			DestroyDevice(&device);
			return status;
		}

		break;
	}
	case GRAPHICS_API_DIRECTX12:
	{
		device->backendPtr = calloc(1, sizeof(DirectX12Backend));
		if (!device->backendPtr)
		{
			DestroyDevice(&device);
			return MGE_MEMORY_ALLOC_FAILED;
		}

		new(device->backendPtr) DirectX12Backend();

		MGE_STATUS status = reinterpret_cast<DirectX12Backend*>(device->backendPtr)->InitializeBackend(device);
		if (MGE_ERROR(status))
		{
			DestroyDevice(&device);
			return status;
		}

		break;
	}
	}

	return MGE_SUCCESS;
}

MGE_STATUS MGEEngine::DestroyDevice(GraphicsDevice** graphicsDevice)
{
	if (!graphicsDevice) return MGE_INVALID_PARAMETER;
	if (*graphicsDevice)
	{
		GraphicsDevice* device = *graphicsDevice;
		if (device->backendPtr)
		{
			switch (device->graphicsAPI)
			{
			case GRAPHICS_API_OPENGL:
			{
				reinterpret_cast<OpenGLBackend*>(device->backendPtr)->ReleaseBackend(device);
				reinterpret_cast<OpenGLBackend*>(device->backendPtr)->~OpenGLBackend();
				break;
			}
			case GRAPHICS_API_VULKAN:
			{
				reinterpret_cast<VulkanBackend*>(device->backendPtr)->ReleaseBackend(device);
				reinterpret_cast<VulkanBackend*>(device->backendPtr)->~VulkanBackend();
				break;
			}
			case GRAPHICS_API_DIRECTX11:
			{
				reinterpret_cast<DirectX11Backend*>(device->backendPtr)->ReleaseBackend(device);
				reinterpret_cast<DirectX11Backend*>(device->backendPtr)->~DirectX11Backend();
				break;
			}
			case GRAPHICS_API_DIRECTX12:
			{
				reinterpret_cast<DirectX12Backend*>(device->backendPtr)->ReleaseBackend(device);
				reinterpret_cast<DirectX12Backend*>(device->backendPtr)->~DirectX12Backend();
				break;
			}
			};
			free(device->backendPtr);
			device->backendPtr = nullptr;
		}

		device->~GraphicsDevice();

		free(device);
		*graphicsDevice = nullptr;
	}

	return MGE_SUCCESS;
}

MGE_STATUS MGEEngine::WaitForDeviceIdle(GraphicsDevice* device)
{
	if (!device || !device->backendPtr) return MGE_INVALID_PARAMETER;

	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL: return reinterpret_cast<OpenGLBackend*>(device->backendPtr)->WaitForDeviceIdle(device);
	case GRAPHICS_API_DIRECTX11: return reinterpret_cast<DirectX11Backend*>(device->backendPtr)->WaitForDeviceIdle(device);
	case GRAPHICS_API_DIRECTX12: return reinterpret_cast<DirectX12Backend*>(device->backendPtr)->WaitForDeviceIdle(device);
	case GRAPHICS_API_VULKAN: return reinterpret_cast<VulkanBackend*>(device->backendPtr)->WaitForDeviceIdle(device);
	}

	return MGE_INVALID_PARAMETER;
}

MGE_STATUS MGEEngine::BeginCommandBuffer(GraphicsDevice* device)
{
	if (!device || !device->backendPtr) return MGE_INVALID_PARAMETER;

	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL: return reinterpret_cast<OpenGLBackend*>(device->backendPtr)->BeginCommandBuffer(device);
	case GRAPHICS_API_DIRECTX11: return reinterpret_cast<DirectX11Backend*>(device->backendPtr)->BeginCommandBuffer(device);
	case GRAPHICS_API_DIRECTX12: return reinterpret_cast<DirectX12Backend*>(device->backendPtr)->BeginCommandBuffer(device);
	case GRAPHICS_API_VULKAN: return reinterpret_cast<VulkanBackend*>(device->backendPtr)->BeginCommandBuffer(device);
	}

	return MGE_INVALID_PARAMETER;
}

MGE_STATUS MGEEngine::BeginFrame(GraphicsDevice* device)
{
	if (!device || !device->backendPtr) return MGE_INVALID_PARAMETER;

	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL: return reinterpret_cast<OpenGLBackend*>(device->backendPtr)->BeginFrame(device);
	case GRAPHICS_API_DIRECTX11: return reinterpret_cast<DirectX11Backend*>(device->backendPtr)->BeginFrame(device);
	case GRAPHICS_API_DIRECTX12: return reinterpret_cast<DirectX12Backend*>(device->backendPtr)->BeginFrame(device);
	case GRAPHICS_API_VULKAN: return reinterpret_cast<VulkanBackend*>(device->backendPtr)->BeginFrame(device);
	}

	return MGE_INVALID_PARAMETER;
}

MGE_STATUS MGEEngine::Present(GraphicsDevice* device)
{
	if (!device || !device->backendPtr) return MGE_INVALID_PARAMETER;

	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL: return reinterpret_cast<OpenGLBackend*>(device->backendPtr)->Present(device);
	case GRAPHICS_API_DIRECTX11: return reinterpret_cast<DirectX11Backend*>(device->backendPtr)->Present(device);
	case GRAPHICS_API_DIRECTX12: return reinterpret_cast<DirectX12Backend*>(device->backendPtr)->Present(device);
	case GRAPHICS_API_VULKAN: return reinterpret_cast<VulkanBackend*>(device->backendPtr)->Present(device);
	}

	return MGE_INVALID_PARAMETER;
}

MGE_STATUS MGEEngine::ExecuteInitCommands(GraphicsDevice* device)
{
	if (!device || !device->backendPtr) return MGE_INVALID_PARAMETER;

	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL: return reinterpret_cast<OpenGLBackend*>(device->backendPtr)->ExecuteInitCommands(device);
	case GRAPHICS_API_DIRECTX11: return reinterpret_cast<DirectX11Backend*>(device->backendPtr)->ExecuteInitCommands(device);
	case GRAPHICS_API_DIRECTX12: return reinterpret_cast<DirectX12Backend*>(device->backendPtr)->ExecuteInitCommands(device);
	case GRAPHICS_API_VULKAN: return reinterpret_cast<VulkanBackend*>(device->backendPtr)->ExecuteInitCommands(device);
	}

	return MGE_INVALID_PARAMETER;
}

MGE_STATUS MGEEngine::ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize)
{
	if (!device || !device->backendPtr || newSize.x == 0 || newSize.y == 0) return MGE_INVALID_PARAMETER;

	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL: return reinterpret_cast<OpenGLBackend*>(device->backendPtr)->ResizeSwapchain(device, newSize);
	case GRAPHICS_API_DIRECTX11: return reinterpret_cast<DirectX11Backend*>(device->backendPtr)->ResizeSwapchain(device, newSize);
	case GRAPHICS_API_DIRECTX12: return reinterpret_cast<DirectX12Backend*>(device->backendPtr)->ResizeSwapchain(device, newSize);
	case GRAPHICS_API_VULKAN: return reinterpret_cast<VulkanBackend*>(device->backendPtr)->ResizeSwapchain(device, newSize);
	}

	return MGE_INVALID_PARAMETER;
}

MGE_STATUS MGEEngine::ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32)
{
	if (!device || !device->backendPtr) return MGE_INVALID_PARAMETER;

	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL: return reinterpret_cast<OpenGLBackend*>(device->backendPtr)->ClearScreen(device, clearColorRGBA32);
	case GRAPHICS_API_DIRECTX11: return reinterpret_cast<DirectX11Backend*>(device->backendPtr)->ClearScreen(device, clearColorRGBA32);
	case GRAPHICS_API_DIRECTX12: return reinterpret_cast<DirectX12Backend*>(device->backendPtr)->ClearScreen(device, clearColorRGBA32);
	case GRAPHICS_API_VULKAN: return reinterpret_cast<VulkanBackend*>(device->backendPtr)->ClearScreen(device, clearColorRGBA32);
	}

	return MGE_INVALID_PARAMETER;
}

MGE_STATUS MGEEngine::ClearDepthBuffer(GraphicsDevice* device)
{
	if (!device || !device->backendPtr) return MGE_INVALID_PARAMETER;

	// Ensure the depth buffer is enabled
	if (!device->renderProps.useDepthBuffer) return MGE_UNSUPPORTED;

	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL: return reinterpret_cast<OpenGLBackend*>(device->backendPtr)->ClearDepthBuffer(device);
	case GRAPHICS_API_DIRECTX11: return reinterpret_cast<DirectX11Backend*>(device->backendPtr)->ClearDepthBuffer(device);
	case GRAPHICS_API_DIRECTX12: return reinterpret_cast<DirectX12Backend*>(device->backendPtr)->ClearDepthBuffer(device);
	case GRAPHICS_API_VULKAN: return reinterpret_cast<VulkanBackend*>(device->backendPtr)->ClearDepthBuffer(device);
	}

	return MGE_INVALID_PARAMETER;
}

std::string MGEEngine::ConvertStatusToStr(MGE_STATUS status)
{
	switch (status)
	{
	case MGE_SUCCESS: return "MGE_SUCCESS";
	case MGE_INVALID_PARAMETER: return "MGE_INVALID_PARAMETER";
	case MGE_MEMORY_ALLOC_FAILED: return "MGE_MEMORY_ALLOC_FAILED";
	case MGE_UNSUPPORTED: return "MGE_UNSUPPORTED";
	case MGE_DEVICE_REMOVED: return "MGE_DEVICE_REMOVED";
	case MGE_NO_SUITABLE_GPU_FOUND: return "MGE_NO_SUITABLE_GPU_FOUND";

	case MGE_UNKNOWN_GRAPHICS_API: return "MGE_UNKNOWN_GRAPHICS_API";
	case MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION: return "MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION";
	case MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION: return "MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION";

	case MGE_WIN32_WINDOW_REGISTRATION_FAILED: return "MGE_WIN32_WINDOW_REGISTRATION_FAILED";
	case MGE_WIN32_WINDOW_CREATION_FAILED: return "MGE_WIN32_WINDOW_CREATION_FAILED";
	case MGE_WIN32_GET_DEVICE_CONTEXT_FAILED: return "MGE_WIN32_GET_DEVICE_CONTEXT_FAILED";
	case MGE_WIN32_SWAP_BUFFERS_FAILED: return "MGE_WIN32_SWAP_BUFFERS_FAILED";
	case MGE_WIN32_CREATE_EVENT_FAILED: return "MGE_WIN32_CREATE_EVENT_FAILED";
	case MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED: return "MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED";

	case MGE_UNSUPPORTED_FORMAT: return "MGE_UNSUPPORTED_FORMAT";
	case MGE_UNSUPPORTED_PRESENT_MODE: return "MGE_UNSUPPORTED_PRESENT_MODE";
	case MGE_UNSUPPORTED_GRAPHICS_API_VERSION: return "MGE_UNSUPPORTED_GRAPHICS_API_VERSION";

	case MGE_INVALID_SWAPCHAIN_FRAMEBUFFER_COUNT: return "MGE_INVALID_SWAPCHAIN_FRAMEBUFFER_COUNT";
	case MGE_INVALID_FRAMES_IN_FLIGHT_COUNT: return "MGE_INVALID_FRAMES_IN_FLIGHT_COUNT";

	case MGE_OPENGL_SET_PIXEL_FORMAT_FAILED: return "MGE_OPENGL_SET_PIXEL_FORMAT_FAILED";
	case MGE_OPENGL_CHOOSE_PIXEL_FORMAT_FAILED: return "MGE_OPENGL_CHOOSE_PIXEL_FORMAT_FAILED";
	case MGE_OPENGL_DESCRIBE_PIXEL_FORMAT_FAILED: return "MGE_OPENGL_DESCRIBE_PIXEL_FORMAT_FAILED";
	case MGE_OPENGL_WAIT_FOR_DEVICE_IDLE_FAILED: return "MGE_OPENGL_WAIT_FOR_DEVICE_IDLE_FAILED";

	case MGE_OPENGL_WGL_CREATE_CONTEXT_FAILED: return "MGE_OPENGL_WGL_CREATE_CONTEXT_FAILED";
	case MGE_OPENGL_WGL_MAKE_CURRENT_FAILED: return "MGE_OPENGL_WGL_MAKE_CURRENT_FAILED";
	case MGE_OPENGL_WGL_CHOOSE_PIXEL_FORMAT_ARB_FAILED: return "MGE_OPENGL_WGL_CHOOSE_PIXEL_FORMAT_ARB_FAILED";
	case MGE_OPENGL_WGL_CREATE_CONTEXT_ATTRIBS_FAILED: return "MGE_OPENGL_WGL_CREATE_CONTEXT_ATTRIBS_FAILED";
	case MGE_OPENGL_WGL_DELETE_CONTEXT_FAILED: return "MGE_OPENGL_WGL_DELETE_CONTEXT_FAILED";

	case MGE_GLAD_LOAD_WGL_FAILED: return "MGE_GLAD_LOAD_WGL_FAILED";
	case MGE_GLAD_LOAD_GL_FAILED: return "MGE_GLAD_LOAD_GL_FAILED";

	case MGE_DX11_CREATE_DEVICE_FAILED: return "MGE_DX11_CREATE_DEVICE_FAILED";
	case MGE_DX11_QUERY_INTERFACE_FAILED: return "MGE_DX11_QUERY_INTERFACE_FAILED";
	case MGE_DX11_GET_ADAPTER_FAILED: return "MGE_DX11_GET_ADAPTER_FAILED";
	case MGE_DX11_GET_PARENT_FAILED: return "MGE_DX11_GET_PARENT_FAILED";
	case MGE_DX11_CREATE_SWAP_CHAIN_FAILED: return "MGE_DX11_CREATE_SWAP_CHAIN_FAILED";
	case MGE_DX11_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED: return "MGE_DX11_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED";
	case MGE_DX11_GET_BUFFER_FAILED: return "MGE_DX11_GET_BUFFER_FAILED";
	case MGE_DX11_CREATE_RENDER_TARGET_VIEW_FAILED: return "MGE_DX11_CREATE_RENDER_TARGET_VIEW_FAILED";
	case MGE_DX11_CREATE_TEXTURE_2D_FAILED: return "MGE_DX11_CREATE_TEXTURE_2D_FAILED";
	case MGE_DX11_CREATE_DEPTH_STENCIL_VIEW_FAILED: return "MGE_DX11_CREATE_DEPTH_STENCIL_VIEW_FAILED";
	case MGE_DX11_PRESENT_FAILED: return "MGE_DX11_PRESENT_FAILED";
	case MGE_DX11_CREATE_QUERY_FAILED: return "MGE_DX11_CREATE_QUERY_FAILED";
	case MGE_DX11_INVALID_MESSAGE_SEVERITY: return "MGE_DX11_INVALID_MESSAGE_SEVERITY";
	case MGE_DX11_SWAPCHAIN_RESIZE_BUFFERS_FAILED: return "MGE_DX11_SWAPCHAIN_RESIZE_BUFFERS_FAILED";

	case MGE_DX12_CREATE_DXGI_FACTORY_FAILED: return "MGE_DX12_CREATE_DXGI_FACTORY_FAILED";
	case MGE_DX12_GET_ADAPTER_DESC1_FAILED: return "MGE_DX12_GET_ADAPTER_DESC1_FAILED";
	case MGE_DX12_NO_SUITABLE_ADAPTER_FOUND: return "MGE_DX12_NO_SUITABLE_ADAPTER_FOUND";
	case MGE_DX12_CREATE_D3D12_DEVICE_FAILED: return "MGE_DX12_CREATE_D3D12_DEVICE_FAILED";
	case MGE_DX12_CREATE_COMMAND_QUEUE_FAILED: return "MGE_DX12_CREATE_COMMAND_QUEUE_FAILED";
	case MGE_DX12_CREATE_COMMAND_ALLOCATOR_FAILED: return "MGE_DX12_CREATE_COMMAND_ALLOCATOR_FAILED";
	case MGE_DX12_CREATE_COMMAND_LIST_FAILED: return "MGE_DX12_CREATE_COMMAND_LIST_FAILED";
	case MGE_DX12_CREATE_FENCE_FAILED: return "MGE_DX12_CREATE_FENCE_FAILED";
	case MGE_DX12_CREATE_SWAP_CHAIN_FAILED: return "MGE_DX12_CREATE_SWAP_CHAIN_FAILED";
	case MGE_DX12_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED: return "MGE_DX12_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED";
	case MGE_DX12_CREATE_RTV_DESCRIPTOR_HEAP_FAILED: return "MGE_DX12_CREATE_RTV_DESCRIPTOR_HEAP_FAILED";
	case MGE_DX12_SWAPCHAIN_GET_BUFFER_FAILED: return "MGE_DX12_SWAPCHAIN_GET_BUFFER_FAILED";
	case MGE_DX12_CREATE_COMMITED_RESOURCE_FAILED: return "MGE_DX12_CREATE_COMMITED_RESOURCE_FAILED";
	case MGE_DX12_CREATE_DSV_DESCRIPTOR_HEAP_FAILED: return "MGE_DX12_CREATE_DSV_DESCRIPTOR_HEAP_FAILED";
	case MGE_DX12_RESET_COMMAND_ALLOCATOR_FAILED: return "MGE_DX12_RESET_COMMAND_ALLOCATOR_FAILED";
	case MGE_DX12_RESET_COMMAND_LIST_FAILED: return "MGE_DX12_RESET_COMMAND_LIST_FAILED";
	case MGE_DX12_CLOSE_COMMAND_LIST_FAILED: return "MGE_DX12_CLOSE_COMMAND_LIST_FAILED";
	case MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED: return "MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED";
	case MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED: return "MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED";
	case MGE_DX12_SWAP_CHAIN_PRESENT_FAILED: return "MGE_DX12_SWAP_CHAIN_PRESENT_FAILED";
	case MGE_DX12_QUERY_INTERFACE_FAILED: return "MGE_DX12_QUERY_INTERFACE_FAILED";
	case MGE_DX12_REGISTER_MESSAGE_CALLBACK_FAILED: return "MGE_DX12_REGISTER_MESSAGE_CALLBACK_FAILED";
	case MGE_DX12_SWAPCHAIN_RESIZE_BUFFERS_FAILED: return "MGE_DX12_SWAPCHAIN_RESIZE_BUFFERS_FAILED";

	case MGE_VULKAN_GET_INSTANCE_EXTENSION_COUNT_FAILED: return "MGE_VULKAN_GET_INSTANCE_EXTENSION_COUNT_FAILED";
	case MGE_VULKAN_GET_INSTANCE_EXTENSIONS_FAILED: return "MGE_VULKAN_GET_INSTANCE_EXTENSIONS_FAILED";
	case MGE_VULKAN_GET_INSTANCE_LAYER_COUNT_FAILED: return "MGE_VULKAN_GET_INSTANCE_LAYER_COUNT_FAILED";
	case MGE_VULKAN_GET_INSTANCE_LAYERS_FAILED: return "MGE_VULKAN_GET_INSTANCE_LAYERS_FAILED";
	case MGE_VULKAN_EXTENSION_NOT_SUPPORTED: return "MGE_VULKAN_EXTENSION_NOT_SUPPORTED";
	case MGE_VULKAN_LAYER_NOT_SUPPORTED: return "MGE_VULKAN_LAYER_NOT_SUPPORTED";
	case MGE_VULKAN_CREATE_INSTANCE_FAILED: return "MGE_VULKAN_CREATE_INSTANCE_FAILED";
	case MGE_VULKAN_CREATE_WIN32_SURFACE_FAILED: return "MGE_VULKAN_CREATE_WIN32_SURFACE_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_COUNT_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_COUNT_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICES_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICES_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSION_COUNT_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSION_COUNT_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSIONS_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSIONS_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMAT_COUNT_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMAT_COUNT_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMATS_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMATS_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_CAPABILITIES_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_CAPABILITIES_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODE_COUNT_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODE_COUNT_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODES_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODES_FAILED";
	case MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_SUPPORT_FAILED: return "MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_SUPPORT_FAILED";
	case MGE_VULKAN_CREATE_DEVICE_FAILED: return "MGE_VULKAN_CREATE_DEVICE_FAILED";
	case MGE_VULKAN_CREATE_COMMAND_POOL_FAILED: return "MGE_VULKAN_CREATE_COMMAND_POOL_FAILED";
	case MGE_VULKAN_ALLOCATE_COMMAND_BUFFER_FAILED: return "MGE_VULKAN_ALLOCATE_COMMAND_BUFFER_FAILED";
	case MGE_VULKAN_CREATE_SEMAPHORE_FAILED: return "MGE_VULKAN_CREATE_SEMAPHORE_FAILED";
	case MGE_VULKAN_CREATE_FENCE_FAILED: return "MGE_VULKAN_CREATE_FENCE_FAILED";
	case MGE_VULKAN_CREATE_SWAPCHAIN_FAILED: return "MGE_VULKAN_CREATE_SWAPCHAIN_FAILED";
	case MGE_VULKAN_GET_NEXT_SWAPCHAIN_IMAGE_INDEX_FAILED: return "MGE_VULKAN_GET_NEXT_SWAPCHAIN_IMAGE_INDEX_FAILED";
	case MGE_VULKAN_GET_SWAPCHAIN_IMAGE_COUNT_FAILED: return "MGE_VULKAN_GET_SWAPCHAIN_IMAGE_COUNT_FAILED";
	case MGE_VULKAN_GET_SWAPCHAIN_IMAGES_FAILED: return "MGE_VULKAN_GET_SWAPCHAIN_IMAGES_FAILED";
	case MGE_VULKAN_NOT_ENOUGH_SWAPCHAIN_IMAGES_CREATED: return "MGE_VULKAN_NOT_ENOUGH_SWAPCHAIN_IMAGES_CREATED";
	case MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED: return "MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED";
	case MGE_VULKAN_CREATE_IMAGE_VIEW_FAILED: return "MGE_VULKAN_CREATE_IMAGE_VIEW_FAILED";
	case MGE_VULKAN_CREATE_DESCRIPTOR_POOL_FAILED: return "MGE_VULKAN_CREATE_DESCRIPTOR_POOL_FAILED";
	case MGE_VULKAN_WAIT_FOR_DEVICE_IDLE_FAILED: return "MGE_VULKAN_WAIT_FOR_DEVICE_IDLE_FAILED";
	case MGE_VULKAN_END_COMMAND_BUFFER_FAILED: return "MGE_VULKAN_END_COMMAND_BUFFER_FAILED";
	case MGE_VULKAN_SUBMIT_QUEUE_FAILED: return "MGE_VULKAN_SUBMIT_QUEUE_FAILED";
	case MGE_VULKAN_WAIT_FOR_FENCES_FAILED: return "MGE_VULKAN_WAIT_FOR_FENCES_FAILED";
	case MGE_VULKAN_RESET_COMMAND_BUFFER_FAILED: return "MGE_VULKAN_RESET_COMMAND_BUFFER_FAILED";
	case MGE_VULKAN_RESET_FENCES_FAILED: return "MGE_VULKAN_RESET_FENCES_FAILED";
	case MGE_VULKAN_SWAPCHAIN_OUT_OF_DATE: return "MGE_VULKAN_SWAPCHAIN_OUT_OF_DATE";
	case MGE_VULKAN_PRESENT_FAILED: return "MGE_VULKAN_PRESENT_FAILED";
	case MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED: return "MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED";
	case MGE_VULKAN_CREATE_DEBUG_UTILS_FAILED: return "MGE_VULKAN_CREATE_DEBUG_UTILS_FAILED";

	case MGE_VMA_CREATE_ALLOCATOR_FAILED: return "MGE_VMA_CREATE_ALLOCATOR_FAILED";
	case MGE_VMA_CREATE_IMAGE_FAILED: return "MGE_VMA_CREATE_IMAGE_FAILED";

	default: break;
	};

	return "MGE_UNKNOWN_ERROR_CODE";
}