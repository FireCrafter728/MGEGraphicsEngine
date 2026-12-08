#pragma once

#include <MGE\Base.hpp>

namespace MGE
{
	// Supported graphics APIs: OpenGL, Vulkan, DirectX11 and DirectX12
	enum GraphicsAPI
	{
		GRAPHICS_API_OPENGL,
		GRAPHICS_API_VULKAN,
		GRAPHICS_API_DIRECTX11,
		GRAPHICS_API_DIRECTX12
	};

	// Resource formats
	enum MGE_FORMAT
	{
		MGE_FORMAT_UNKNOWN = 0,

		MGE_FORMAT_R8_UNORM, // 8-bit normalized red
		MGE_FORMAT_R8_SNORM, // 8-bit signed normalized red
		MGE_FORMAT_R8_UINT, // 8-bit unsigned red
		MGE_FORMAT_R8_SINT, // 8-bit signed red

		MGE_FORMAT_R8G8_UNORM, // 8-bit normalized red-green
		MGE_FORMAT_R8G8_SNORM, // 8-bit signed normalized red-green
		MGE_FORMAT_R8G8_UINT, // 8-bit unsigned red-green
		MGE_FORMAT_R8G8_SINT, // 8-bit signed red-green

		MGE_FORMAT_R8G8B8A8_UNORM, // 8-bit normalized RGBA
		MGE_FORMAT_R8G8B8A8_SNORM, // 8-bit signed normalized RGBA
		MGE_FORMAT_R8G8B8A8_UINT, // 8-bit unsigned RGBA
		MGE_FORMAT_R8G8B8A8_SINT, // 8-bit signed RGBA
		MGE_FORMAT_R8G8B8A8_SRGB, // 8-bit sRGB RGBA

		MGE_FORMAT_B8G8R8A8_UNORM, // 8-bit normalized BGRA
		MGE_FORMAT_B8G8R8A8_SRGB, // 8-bit sRGB BGRA

		MGE_FORMAT_R16_UNORM, // 16-bit normalized red
		MGE_FORMAT_R16_SNORM, // 16-bit signed normalized red
		MGE_FORMAT_R16_UINT, // 16-bit unsigned red
		MGE_FORMAT_R16_SINT, // 16-bit signed red
		MGE_FORMAT_R16_FLOAT, // 16-bit floating-point red

		MGE_FORMAT_R16G16_UNORM, // 16-bit normalized red-green
		MGE_FORMAT_R16G16_SNORM, // 16-bit signed normalized red-green
		MGE_FORMAT_R16G16_UINT, // 16-bit unsigned red-green
		MGE_FORMAT_R16G16_SINT, // 16-bit signed red-green
		MGE_FORMAT_R16G16_FLOAT, // 16-bit floating-point red-green

		MGE_FORMAT_R16G16B16A16_UNORM, // 16-bit normalized RGBA
		MGE_FORMAT_R16G16B16A16_SNORM, // 16-bit signed normalized RGBA
		MGE_FORMAT_R16G16B16A16_UINT, // 16-bit unsigned RGBA
		MGE_FORMAT_R16G16B16A16_SINT, // 16-bit signed RGBA
		MGE_FORMAT_R16G16B16A16_FLOAT, // 16-bit floating-point RGBA

		MGE_FORMAT_R32_UINT, // 32-bit unsigned integer
		MGE_FORMAT_R32_SINT, // 32-bit signed integer
		MGE_FORMAT_R32_FLOAT, // 32-bit floating point value

		MGE_FORMAT_R32G32_UINT, // 32-bit unsigned red-green
		MGE_FORMAT_R32G32_SINT, // 32-bit signed red-green
		MGE_FORMAT_R32G32_FLOAT, // 32-bit floating point red-green

		MGE_FORMAT_R32G32B32_UINT, // 32-bit unsigned RGB
		MGE_FORMAT_R32G32B32_SINT, // 32-bit signed RGB
		MGE_FORMAT_R32G32B32_FLOAT, // 32-bit floating point RGB

		MGE_FORMAT_R32G32B32A32_UINT, // 32-bit unsigned RGBA
		MGE_FORMAT_R32G32B32A32_SINT, // 32-bit signed RGBA
		MGE_FORMAT_R32G32B32A32_FLOAT, // 32-bit floating point RGBA

		MGE_FORMAT_D16_UNORM, // 16-bit depth
		MGE_FORMAT_D32_FLOAT, // 32-bit floating point depth
		MGE_FORMAT_D16_UNORM_S8_UINT, // 16-bit depth, 8-bit stencil
		MGE_FORMAT_D24_UNORM_S8_UINT, // 24-bit depth, 8-bit stencil
		MGE_FORMAT_D32_FLOAT_S8_UINT, // 32-bit floating point depth, 8-bit stencil
		MGE_FORMAT_S8_UINT, // 8-bit stencil
	};

	// Present modes
	enum PresentMode
	{
		PRESENT_MODE_UNKNOWN = 0,
		PRESENT_MODE_FIFO, // Traditional VSync, no frames are discarded
		PRESENT_MODE_IMMEDIATE, // VSync off, frames presented immediatelly, may cause screen tearing
		PRESENT_MODE_MAILBOX, // Vulkan-only, newer frames override older queued frames, low latency and no screen tearing, but may waste more GPU resources
		PRESENT_MODE_FIFO_RELAXED, // Vulkan-only, similar to FIFO, but allows tearing if a frame misses a refresh deadline
	};

	// Rendering properties
	struct RenderingProperties
	{
		MGE_FORMAT surfaceFormat;
		glm::u32vec2 surfaceResolution;
	
		uint32_t swapchainBufferCount; // Total framebuffers created for the swapchain
		uint32_t framesInFlight; // Amount of command buffers to create to be able to record new frames whilst the GPU is rendering the submitted ones, 1 specifies that the CPU should block until the GPU has finished, 2 is a good default choice, 3 is a good choice for GPU intensive games, above that it might not be very useful. NOTE: This setting only applies to DirectX12 and Vulkan
		
		bool useDepthBuffer;
		MGE_FORMAT depthBufferFormat;
		float depthBufferClearValue;

		PresentMode presentMode;
	};

	// Global graphics context
	struct GraphicsDevice
	{
		// Graphics API Properties
		GraphicsAPI graphicsAPI;
		uint32_t APIMajorVersion;
		uint32_t APIMinorVersion;

		// Window properties
		HWND hWnd;
		HINSTANCE hInstance;

		// Debug properties
		
		bool debugLayers = false;
		FILE* debugOutput = nullptr; // Can be stdout, stderr or a separate file

		// Graphics Configs

		RenderingProperties renderProps;

		// Private stuff

		void* backendPtr;
	};

	// Parameter descriptors
	struct MGEInitDesc
	{
		GraphicsAPI graphicsAPI;
		uint32_t APIMajorVersion;
		uint32_t APIMinorVersion;

		HWND hWnd;
		HINSTANCE hInstance;

		bool enableDebugLayers = false;
		FILE* debugOutput = nullptr;

		RenderingProperties renderProps;
	};

	// Return status

	enum MGE_STATUS : uint32_t
	{
		//
		// General / Win32 statuses, range 0x0000-0x0FFF
		//

		// General statuses, range 0x0000-0x00FF
		MGE_SUCCESS = 0x00,
		MGE_INVALID_PARAMETER = 0x01,
		MGE_MEMORY_ALLOC_FAILED = 0x02,
		MGE_UNSUPPORTED = 0x03,
		MGE_DEVICE_REMOVED = 0x04,
		MGE_NO_SUITABLE_GPU_FOUND = 0x05,

		// Graphics/Window API statuses, range 0x0100-0x01FF
		MGE_UNKNOWN_GRAPHICS_API = 0x100,
		MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION = 0x101,
		MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION = 0x102,

		// Win32 statuses, range 0x0200-0x02FF
		MGE_WIN32_WINDOW_REGISTRATION_FAILED = 0x200,
		MGE_WIN32_WINDOW_CREATION_FAILED = 0x201,
		MGE_WIN32_GET_DEVICE_CONTEXT_FAILED = 0x202,
		MGE_WIN32_SWAP_BUFFERS_FAILED = 0x203,
		MGE_WIN32_CREATE_EVENT_FAILED = 0x204,
		MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED = 0x205,

		// Feature/API support statuses, range 0x0300-0x03FF
		MGE_UNSUPPORTED_FORMAT = 0x300,
		MGE_UNSUPPORTED_PRESENT_MODE = 0x301,
		MGE_UNSUPPORTED_GRAPHICS_API_VERSION = 0x302,

		// Verification statuses, range 0x0400-0x04FF
		MGE_INVALID_SWAPCHAIN_FRAMEBUFFER_COUNT = 0x400,
		MGE_INVALID_FRAMES_IN_FLIGHT_COUNT = 0x401,

		//
		// OpenGL specific statuses, range 0x1000-0x1FFF
		//

		// Core OpenGL statuses, range 0x1000-0x10FF
		MGE_OPENGL_SET_PIXEL_FORMAT_FAILED = 0x1000,
		MGE_OPENGL_CHOOSE_PIXEL_FORMAT_FAILED = 0x1001,
		MGE_OPENGL_DESCRIBE_PIXEL_FORMAT_FAILED = 0x1002,
		MGE_OPENGL_WAIT_FOR_DEVICE_IDLE_FAILED = 0x1003,

		// OpenGL WGL statuses, range 0x1100-0x11FF
		MGE_OPENGL_WGL_CREATE_CONTEXT_FAILED = 0x1100,
		MGE_OPENGL_WGL_MAKE_CURRENT_FAILED = 0x1101,
		MGE_OPENGL_WGL_CHOOSE_PIXEL_FORMAT_ARB_FAILED = 0x1102,
		MGE_OPENGL_WGL_CREATE_CONTEXT_ATTRIBS_FAILED = 0x1103,
		MGE_OPENGL_WGL_DELETE_CONTEXT_FAILED = 0x1104,

		// GLAD statuses, range 0x1200-0x12FF
		MGE_GLAD_LOAD_WGL_FAILED = 0x1200,
		MGE_GLAD_LOAD_GL_FAILED = 0x1201,

		//
		// DirectX11 specific statuses, range 0x2000-0x2FFF
		//

		MGE_DX11_CREATE_DEVICE_FAILED = 0x2000,
		MGE_DX11_QUERY_INTERFACE_FAILED = 0x2001,
		MGE_DX11_GET_ADAPTER_FAILED = 0x2002,
		MGE_DX11_GET_PARENT_FAILED = 0x2003,
		MGE_DX11_CREATE_SWAP_CHAIN_FAILED = 0x2004,
		MGE_DX11_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED = 0x2005,
		MGE_DX11_GET_BUFFER_FAILED = 0x2006,
		MGE_DX11_CREATE_RENDER_TARGET_VIEW_FAILED = 0x2007,
		MGE_DX11_CREATE_TEXTURE_2D_FAILED = 0x2008,
		MGE_DX11_CREATE_DEPTH_STENCIL_VIEW_FAILED = 0x2009,
		MGE_DX11_PRESENT_FAILED = 0x200A,
		MGE_DX11_CREATE_QUERY_FAILED = 0x200B,
		MGE_DX11_INVALID_MESSAGE_SEVERITY = 0x200C,
		MGE_DX11_SWAPCHAIN_RESIZE_BUFFERS_FAILED = 0x200D,

		//
		// DirectX12 specific statuses, range 0x3000-0x3FFF
		//

		MGE_DX12_CREATE_DXGI_FACTORY_FAILED = 0x3000,
		MGE_DX12_GET_ADAPTER_DESC1_FAILED = 0x3001,
		MGE_DX12_NO_SUITABLE_ADAPTER_FOUND = 0x3002,
		MGE_DX12_CREATE_D3D12_DEVICE_FAILED = 0x3003,
		MGE_DX12_CREATE_COMMAND_QUEUE_FAILED = 0x3004,
		MGE_DX12_CREATE_COMMAND_ALLOCATOR_FAILED = 0x3005,
		MGE_DX12_CREATE_COMMAND_LIST_FAILED = 0x3006,
		MGE_DX12_CREATE_FENCE_FAILED = 0x3007,
		MGE_DX12_CREATE_SWAP_CHAIN_FAILED = 0x3008,
		MGE_DX12_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED = 0x3009,
		MGE_DX12_CREATE_RTV_DESCRIPTOR_HEAP_FAILED = 0x300A,
		MGE_DX12_SWAPCHAIN_GET_BUFFER_FAILED = 0x300B,
		MGE_DX12_CREATE_COMMITED_RESOURCE_FAILED = 0x300C,
		MGE_DX12_CREATE_DSV_DESCRIPTOR_HEAP_FAILED = 0x300D,
		MGE_DX12_RESET_COMMAND_ALLOCATOR_FAILED = 0x300E,
		MGE_DX12_RESET_COMMAND_LIST_FAILED = 0x300F,
		MGE_DX12_CLOSE_COMMAND_LIST_FAILED = 0x3010,
		MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED = 0x3011,
		MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED = 0x3012,
		MGE_DX12_SWAP_CHAIN_PRESENT_FAILED = 0x3013,
		MGE_DX12_QUERY_INTERFACE_FAILED = 0x3014,
		MGE_DX12_REGISTER_MESSAGE_CALLBACK_FAILED = 0x3015,
		MGE_DX12_SWAPCHAIN_RESIZE_BUFFERS_FAILED = 0x3016,

		//
		// Vulkan specific statuses, range 0x4000-0x4FFF
		//

		// Vulkan statuses, range 0x4000-0x4EFF
		MGE_VULKAN_GET_INSTANCE_EXTENSION_COUNT_FAILED = 0x4000,
		MGE_VULKAN_GET_INSTANCE_EXTENSIONS_FAILED = 0x4001,
		MGE_VULKAN_GET_INSTANCE_LAYER_COUNT_FAILED = 0x4002,
		MGE_VULKAN_GET_INSTANCE_LAYERS_FAILED = 0x4003,
		MGE_VULKAN_EXTENSION_NOT_SUPPORTED = 0x4004,
		MGE_VULKAN_LAYER_NOT_SUPPORTED = 0x4005,
		MGE_VULKAN_CREATE_INSTANCE_FAILED = 0x4006,
		MGE_VULKAN_CREATE_WIN32_SURFACE_FAILED = 0x4007,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_COUNT_FAILED = 0x4008,
		MGE_VULKAN_GET_PHYSICAL_DEVICES_FAILED = 0x4009,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSION_COUNT_FAILED = 0x400A,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSIONS_FAILED = 0x400B,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMAT_COUNT_FAILED = 0x400C,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMATS_FAILED = 0x400D,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_CAPABILITIES_FAILED = 0x400E,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODE_COUNT_FAILED = 0x400F,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODES_FAILED = 0x4010,
		MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_SUPPORT_FAILED = 0x4011,
		MGE_VULKAN_CREATE_DEVICE_FAILED = 0x4012,
		MGE_VULKAN_CREATE_COMMAND_POOL_FAILED = 0x4013,
		MGE_VULKAN_ALLOCATE_COMMAND_BUFFER_FAILED = 0x4014,
		MGE_VULKAN_CREATE_SEMAPHORE_FAILED = 0x4015,
		MGE_VULKAN_CREATE_FENCE_FAILED = 0x4016,
		MGE_VULKAN_CREATE_SWAPCHAIN_FAILED = 0x4017,
		MGE_VULKAN_GET_NEXT_SWAPCHAIN_IMAGE_INDEX_FAILED = 0x4018,
		MGE_VULKAN_GET_SWAPCHAIN_IMAGE_COUNT_FAILED = 0x4019,
		MGE_VULKAN_GET_SWAPCHAIN_IMAGES_FAILED = 0x401A,
		MGE_VULKAN_NOT_ENOUGH_SWAPCHAIN_IMAGES_CREATED = 0x401B,
		MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED = 0x401C,
		MGE_VULKAN_CREATE_IMAGE_VIEW_FAILED = 0x401D,
		MGE_VULKAN_CREATE_DESCRIPTOR_POOL_FAILED = 0x401E,
		MGE_VULKAN_WAIT_FOR_DEVICE_IDLE_FAILED = 0x401F,
		MGE_VULKAN_END_COMMAND_BUFFER_FAILED = 0x4020,
		MGE_VULKAN_SUBMIT_QUEUE_FAILED = 0x4021,
		MGE_VULKAN_WAIT_FOR_FENCES_FAILED = 0x4022,
		MGE_VULKAN_RESET_COMMAND_BUFFER_FAILED = 0x4023,
		MGE_VULKAN_RESET_FENCES_FAILED = 0x4024,
		MGE_VULKAN_SWAPCHAIN_OUT_OF_DATE = 0x4025,
		MGE_VULKAN_PRESENT_FAILED = 0x4026,
		MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED = 0x4027,
		MGE_VULKAN_CREATE_DEBUG_UTILS_FAILED = 0x4028,

		// VMA Specific statuses, range 0x4F00-0x4FFF
		MGE_VMA_CREATE_ALLOCATOR_FAILED = 0x4F00,
		MGE_VMA_CREATE_IMAGE_FAILED = 0x4F01,
	};

#define MGE_ERROR(status) ((status) != MGE::MGE_SUCCESS)
}

// Add support to printing MGE_STATUS using std::println and std::format
template<>
struct std::formatter<MGE::MGE_STATUS> : std::formatter<uint32_t>
{
	auto format(MGE::MGE_STATUS status, std::format_context& ctx) const
	{
		return std::formatter<uint32_t>::format(
			static_cast<uint32_t>(status), ctx
		);
	}
};

// Add support to printing VkResult using std::println and std::format
template<>
struct std::formatter<VkResult> : std::formatter<uint32_t>
{
	auto format(VkResult status, std::format_context& ctx) const
	{
		return std::formatter<uint32_t>::format(
			static_cast<uint32_t>(status), ctx
		);
	}
};