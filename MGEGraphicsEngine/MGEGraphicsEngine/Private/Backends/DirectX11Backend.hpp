#pragma once

#include <MGE\Types.hpp>

namespace MGE
{
	class DirectX11Backend
	{
	public:
		MGE_STATUS InitializeBackend(GraphicsDevice* device);
		MGE_STATUS ReleaseBackend(GraphicsDevice* device);
		MGE_STATUS WaitForDeviceIdle(GraphicsDevice* device);

		MGE_STATUS BeginCommandBuffer(GraphicsDevice* device); // Compatibility-only, no actual operations done
		MGE_STATUS BeginFrame(GraphicsDevice* device); // Compatibility-only, no actual operations done
		MGE_STATUS Present(GraphicsDevice* device); // Swap swapchain buffers
		MGE_STATUS ExecuteInitCommands(GraphicsDevice* device); // Compatibility-only, no actual operations done
		MGE_STATUS ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize); // Resize the swapchain and RTVs

		MGE_STATUS ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32); // Clear the screen to a clear color
		MGE_STATUS ClearDepthBuffer(GraphicsDevice* device); // Clear the depth buffer

	private:
		MGE_STATUS FlushD3D11InfoQueue(GraphicsDevice* device);

	private:
		ComPtr<ID3D11Device> d3d11Device = nullptr;
		ComPtr<ID3D11DeviceContext> d3d11DeviceContext = nullptr;

		ComPtr<IDXGIDevice> dxgiDevice = nullptr;
		ComPtr<IDXGIAdapter> dxgiAdapter = nullptr;
		ComPtr<IDXGIFactory2> dxgiFactory = nullptr;

		ComPtr<IDXGISwapChain3> dxgiSwapChain = nullptr;

		ComPtr<ID3D11RenderTargetView> d3d11RTV = nullptr;

		ComPtr<ID3D11Texture2D> d3d11DepthBuffer = nullptr;
		ComPtr<ID3D11DepthStencilView> d3d11DepthStencilView = nullptr;

		ComPtr<ID3D11InfoQueue> d3d11InfoQueue = nullptr;
	};
}