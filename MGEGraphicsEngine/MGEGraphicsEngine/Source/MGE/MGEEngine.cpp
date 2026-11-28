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

	// The backend number has the API version info encoded in itself.
	// bits 0-3: API Minor version
	// bits 4-7: API Major version
	// bits 8-11: API Index, 1: OpenGL, 2: Vulkan, 3: DirectX11, 4: DirectX12
	uint32_t backendNumber = initDesc->backend;

	uint8_t APIIndex = (backendNumber >> 8) & 0xF;
	switch (APIIndex)
	{
	case 1: device->graphicsAPI = GRAPHICS_API_OPENGL; break;
	case 2: device->graphicsAPI = GRAPHICS_API_VULKAN; device->APIMajorVersion = 1; break;
	case 3: device->graphicsAPI = GRAPHICS_API_DIRECTX11; device->APIMajorVersion = 11; break;
	case 4: device->graphicsAPI = GRAPHICS_API_DIRECTX12; device->APIMajorVersion = 12; break;
	default:
	{
		DestroyDevice(&device);
		return MGE_UNKNOWN_GRAPHICS_API;
	}
	};

	if (device->graphicsAPI == GRAPHICS_API_OPENGL) device->APIMajorVersion = (backendNumber >> 4) & 0xF; // Major version only differs for OpenGL, for other APIs the 2nd number is a placeholder value to ensure correct bit positions
	device->APIMinorVersion = backendNumber & 0xF;

	// Validate the major/minor versions
	switch (APIIndex)
	{
	case 1:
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
	case 2:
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
	case 3:
	{
		// Supported DirectX11 feature levels: 11.0 and 11.1
		if (device->APIMajorVersion != 11)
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
	case 4:
	{
		// Supported DirectX12 feature levels: 12.0, 12.1, 12.2
		if (device->APIMajorVersion != 12)
		{
			DestroyDevice(&device);
			return MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION;
		}
		if (device->APIMinorVersion > 2)
		{
			DestroyDevice(&device);
			return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
		}
		break;
	}
	};

	// Validate the Window API parameters
	device->windowAPI = initDesc->windowAPI;
	if (device->windowAPI != WINDOW_API_WIN32)
	{
		DestroyDevice(&device);
		return MGE_UNKNOWN_WINDOW_API;
	}

	if (!initDesc->win32Params.hInstance || !initDesc->win32Params.windowHandle)
	{
		DestroyDevice(&device);
		return MGE_INVALID_PARAMETER;
	}

	device->win32Params = initDesc->win32Params;

	// Store the debug layer information
	device->debugLayers = initDesc->enableDebugLayers;
	device->debugOutput = initDesc->debugOutput; // Do not validate if it's nullptr, as for some backends nullptr means use the default logging mechanizm(if one is present)

	// Allocate memory and execute the initialization for the Graphics Backend
	switch (device->graphicsAPI)
	{
	case GRAPHICS_API_OPENGL:
	{
		device->BackendPtr = calloc(1, sizeof(OpenGLBackend));
		if (!device->BackendPtr)
		{
			DestroyDevice(&device);
			return MGE_MEMORY_ALLOC_FAILED;
		}

		new(device->BackendPtr) OpenGLBackend();

		MGE_STATUS status = reinterpret_cast<OpenGLBackend*>(device->BackendPtr)->InitializeBackend(device);
		if (MGE_ERROR(status))
		{
			DestroyDevice(&device);
			return status;
		}

		break;
	}
	case GRAPHICS_API_VULKAN:
	{
		device->BackendPtr = calloc(1, sizeof(VulkanBackend));
		if (!device->BackendPtr)
		{
			DestroyDevice(&device);
			return MGE_MEMORY_ALLOC_FAILED;
		}

		new(device->BackendPtr) VulkanBackend();

		MGE_STATUS status = reinterpret_cast<VulkanBackend*>(device->BackendPtr)->InitializeBackend(device);
		if (MGE_ERROR(status))
		{
			DestroyDevice(&device);
			return status;
		}

		break;
	}
	case GRAPHICS_API_DIRECTX11:
	{
		device->BackendPtr = calloc(1, sizeof(DirectX11Backend));
		if (!device->BackendPtr)
		{
			DestroyDevice(&device);
			return MGE_MEMORY_ALLOC_FAILED;
		}

		new(device->BackendPtr) DirectX11Backend();

		MGE_STATUS status = reinterpret_cast<DirectX11Backend*>(device->BackendPtr)->InitializeBackend(device);
		if (MGE_ERROR(status))
		{
			DestroyDevice(&device);
			return status;
		}

		break;
	}
	case GRAPHICS_API_DIRECTX12:
	{
		device->BackendPtr = calloc(1, sizeof(DirectX12Backend));
		if (!device->BackendPtr)
		{
			DestroyDevice(&device);
			return MGE_MEMORY_ALLOC_FAILED;
		}

		new(device->BackendPtr) DirectX12Backend();

		MGE_STATUS status = reinterpret_cast<DirectX12Backend*>(device->BackendPtr)->InitializeBackend(device);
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
		if (device->BackendPtr)
		{
			switch (device->graphicsAPI)
			{
			case GRAPHICS_API_OPENGL:
			{
				reinterpret_cast<OpenGLBackend*>(device->BackendPtr)->ReleaseBackend(device);
				reinterpret_cast<OpenGLBackend*>(device->BackendPtr)->~OpenGLBackend();
				break;
			}
			case GRAPHICS_API_VULKAN:
			{
				reinterpret_cast<VulkanBackend*>(device->BackendPtr)->ReleaseBackend(device);
				reinterpret_cast<VulkanBackend*>(device->BackendPtr)->~VulkanBackend();
				break;
			}
			case GRAPHICS_API_DIRECTX11:
			{
				reinterpret_cast<DirectX11Backend*>(device->BackendPtr)->ReleaseBackend(device);
				reinterpret_cast<DirectX11Backend*>(device->BackendPtr)->~DirectX11Backend();
				break;
			}
			case GRAPHICS_API_DIRECTX12:
			{
				reinterpret_cast<DirectX12Backend*>(device->BackendPtr)->ReleaseBackend(device);
				reinterpret_cast<DirectX12Backend*>(device->BackendPtr)->~DirectX12Backend();
				break;
			}
			};
			free(device->BackendPtr);
			device->BackendPtr = nullptr;
		}

		device->~GraphicsDevice();

		free(device);
		*graphicsDevice = nullptr;
	}

	return MGE_SUCCESS;
}