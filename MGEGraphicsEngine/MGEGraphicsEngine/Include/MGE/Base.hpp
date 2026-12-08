#pragma once

// C Standard Libraries

#include <cstdint>
#include <cstdlib>
#include <cstdio>

// C++ Standard Libraries

#include <new>
#include <format>
#include <vector>
#include <algorithm>
#include <print>

// GLM

#include <glm\glm.hpp>

// Win32 Includes

#define NOMINMAX
#define _WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <wrl.h> // For ComPtr
using namespace Microsoft::WRL;

// Graphics API Includes

#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h> // Vulkan
#include <vulkan/vulkan_win32.h> // Win32 surface support
#include <vma/vk_mem_alloc.h> // VMA Helper library

#include <d3d11.h> // DirectX11
#include <d3d12.h> // DirectX12
#include <dxgi1_6.h> // DXGI for DirectX11 and DirectX12

#include <glad\gl.h> // GLAD: OpenGL Loader
#include <glad\wgl.h> // Win32 support for OpenGL

#ifdef MGEGRAPHICSENGINE_EXPORTS
#define MGE_API __declspec(dllexport)
#else
#define MGE_API __declspec(dllimport)
#endif