#pragma once

// C Standard Libraries

#include <cstdint>
#include <cstdlib>
#include <cstdio>

// C++ Standard Libraries

#include <new>

// GLM

#include <glm\glm.hpp>

// Win32 Includes

#define NOMINMAX
#define _WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <wrl/client.h> // For ComPtr

// Graphics API Includes

#include <vulkan/vulkan.h> // Vulkan

#include <d3d11.h> // DirectX11
#include <d3d12.h> // DirectX12
#include <dxgi1_6.h> // DXGI for DirectX11 and DirectX12

#include <Private\glad\gl.h> // GLAD: OpenGL Loader
#include <Private\glad\wgl.h> // Win32 support for OpenGL

#ifdef MGEGRAPHICSENGINE_EXPORTS
#define MGE_API __declspec(dllexport)
#else
#define MGE_API __declspec(dllimport)
#endif