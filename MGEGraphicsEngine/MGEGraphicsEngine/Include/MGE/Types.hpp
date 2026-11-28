#pragma once

#include <MGE\Base.hpp>

namespace MGE
{
	// Supported Graphics API Backends: Vulkan, OpenGL, DirectX11, DirectX12
	enum GraphicsBackend : uint32_t
	{
		GRAPHICS_BACKEND_UNSPECIFIED = 0,
		// OpenGL versions 3.0-4.6
		GRAPHICS_BACKEND_OPENGL_3_0 = 0x130,
		GRAPHICS_BACKEND_OPENGL_3_1 = 0x131,
		GRAPHICS_BACKEND_OPENGL_3_2 = 0x132,
		GRAPHICS_BACKEND_OPENGL_3_3 = 0x133,
		GRAPHICS_BACKEND_OPENGL_4_0 = 0x140,
		GRAPHICS_BACKEND_OPENGL_4_1 = 0x141,
		GRAPHICS_BACKEND_OPENGL_4_2 = 0x142,
		GRAPHICS_BACKEND_OPENGL_4_3 = 0x143,
		GRAPHICS_BACKEND_OPENGL_4_4 = 0x144,
		GRAPHICS_BACKEND_OPENGL_4_5 = 0x145,
		GRAPHICS_BACKEND_OPENGL_4_6 = 0x146,

		// Vulkan versions 1.0-1.4
		GRAPHICS_BACKEND_VULKAN_1_0 = 0x210,
		GRAPHICS_BACKEND_VULKAN_1_1 = 0x211,
		GRAPHICS_BACKEND_VULKAN_1_2 = 0x212,
		GRAPHICS_BACKEND_VULKAN_1_3 = 0x213,
		GRAPHICS_BACKEND_VULKAN_1_4 = 0x214,

		// DirectX11 Feature Levels 11.0 and 11.1
		GRAPHICS_BACKEND_DIRECTX11_0 = 0x310,
		GRAPHICS_BACKEND_DIRECTX11_1 = 0x311,

		// DirectX12 Feature levels 12.0-12.2
		GRAPHICS_BACKEND_DIRECTX12_0 = 0x420,
		GRAPHICS_BACKEND_DIRECTX12_1 = 0x421,
		GRAPHICS_BACKEND_DIRECTX12_2 = 0x422,
	};

	enum GraphicsAPI
	{
		GRAPHICS_API_OPENGL,
		GRAPHICS_API_VULKAN,
		GRAPHICS_API_DIRECTX11,
		GRAPHICS_API_DIRECTX12
	};

	// Supported window APIs: Win32
	// Window has to be created by the caller, not by the engine
	enum WindowAPI
	{
		WINDOW_API_WIN32,
	};

	// Window API Descriptors
	struct Win32Params
	{
		HINSTANCE hInstance;
		HWND windowHandle;
	};

	// Global graphics context
	struct GraphicsDevice
	{
		GraphicsAPI graphicsAPI;
		uint32_t APIMajorVersion;
		uint32_t APIMinorVersion;

		WindowAPI windowAPI;
		union
		{
			Win32Params win32Params;
		};

		bool debugLayers = false;
		FILE* debugOutput = nullptr; // Can be stdout, stderr or a separate file

		void* BackendPtr;
	};

	// Parameter descriptors
	struct MGEInitDesc
	{
		GraphicsBackend backend;
		WindowAPI windowAPI;

		union
		{
			Win32Params win32Params;

			// More Window API parameter structs go here
		};

		bool enableDebugLayers = false;
		FILE* debugOutput = nullptr;
	};

	// Return status

	enum MGE_STATUS
	{
		MGE_SUCCESS = 0x00,
		MGE_INVALID_PARAMETER = 0x01,
		MGE_MEMORY_ALLOC_FAILED = 0x02,

		MGE_UNKNOWN_GRAPHICS_API = 0x100,
		MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION = 0x101,
		MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION = 0x102,
		MGE_UNKNOWN_WINDOW_API = 0x103,
	};

#define MGE_ERROR(status) ((status) != MGE_SUCCESS)
}