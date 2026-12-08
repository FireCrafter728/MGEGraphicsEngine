#pragma once

#include <MGE\Types.hpp>

namespace MGE
{
	struct DX12FrameResource
	{
		ComPtr<ID3D12CommandAllocator> d3d12CommandAllocator;
		ComPtr<ID3D12GraphicsCommandList> d3d12CommandList;
		uint64_t fenceValue;
	};

	struct DX12BackBufferResource
	{
		ComPtr<ID3D12Resource> backBuffer;
		D3D12_RESOURCE_STATES currentBackBufferResourceState;
		uint64_t fenceValue;

		ComPtr<ID3D12Resource> depthBuffer;
	};

	class DirectX12Backend
	{
	public:
		MGE_STATUS InitializeBackend(GraphicsDevice* device);
		MGE_STATUS ReleaseBackend(GraphicsDevice* device);
		MGE_STATUS WaitForDeviceIdle(GraphicsDevice* device);

		MGE_STATUS BeginCommandBuffer(GraphicsDevice* device); // Start the current command buffer
		MGE_STATUS BeginFrame(GraphicsDevice* device); // Setup the swapchain images for render commands
		MGE_STATUS Present(GraphicsDevice* device); // Swap swapchain buffers
		MGE_STATUS ExecuteInitCommands(GraphicsDevice* device); // Execute the initialization commands in the command list
		MGE_STATUS ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize);

		MGE_STATUS ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32); // Clear the screen to a clear color
		MGE_STATUS ClearDepthBuffer(GraphicsDevice* device); // Clear the depth buffer
	private:
		// Private functions
		MGE_STATUS ExecuteCommandList(GraphicsDevice* device);
		static void CALLBACK D3D12DebugCallback(D3D12_MESSAGE_CATEGORY category, D3D12_MESSAGE_SEVERITY severity, D3D12_MESSAGE_ID id, LPCSTR desc, void* ctx);

		MGE_STATUS CreateBackBufferResources(GraphicsDevice* device);
		MGE_STATUS CreateDepthBuffers(GraphicsDevice* device);

	private:
		// Core D3D12/DXGI pointers
		ComPtr<IDXGIFactory6> dxgiFactory = nullptr;
		ComPtr<ID3D12Device> d3d12Device = nullptr;

		// Frame-in-flight and command stuff
		ComPtr<ID3D12CommandQueue> d3d12CommandQueue = nullptr;
		std::vector<DX12FrameResource> frames;

		size_t currentFrameIdx = 0;
		uint64_t nextFenceValue = 1;
		ComPtr<ID3D12Fence> d3d12CommandFence = nullptr;
		HANDLE fenceEvent = nullptr;

		// DXGI Swapchain, RTVs and Depth Buffers/DSVs
		ComPtr<IDXGISwapChain3> dxgiSwapChain = nullptr;
		ComPtr<ID3D12DescriptorHeap> d3d12RTVDescriptorHeap = nullptr;
		ComPtr<ID3D12DescriptorHeap> d3d12DSVDescriptorHeap = nullptr;
		std::vector<DX12BackBufferResource> backBuffers;
		size_t currentBackBufferIndex = 0;

		UINT dsvDescriptorSize = 0;
		UINT rtvDescriptorSize = 0;

		// Cached viewport and scissor rects
		D3D12_VIEWPORT d3d12Viewport = {};
		D3D12_RECT d3d12ScissorRect = {};

		ComPtr<ID3D12InfoQueue1> d3d12InfoQueue = nullptr;
		DWORD msgCallbackCookie = 0;
	};
}
