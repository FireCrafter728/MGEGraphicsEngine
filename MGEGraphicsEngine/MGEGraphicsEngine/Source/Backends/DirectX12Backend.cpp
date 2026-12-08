#include <Private\Backends\DirectX12Backend.hpp>

#include <Private\Utility\Logger.hpp>

using namespace MGE;

DXGI_FORMAT ConvertMGEFormatToDXGIFormat(MGE::MGE_FORMAT format);

#pragma region DirectX12 Initialization

MGE_STATUS DirectX12Backend::InitializeBackend(GraphicsDevice* device)
{
	//
	// If using debug layers, create them
	//

	UINT factoryFlags = 0;
	HRESULT hr;

	if (device->debugLayers)
	{
		ID3D12Debug* debugController = nullptr;

		hr = D3D12GetDebugInterface(IID_PPV_ARGS(&debugController));

		if (SUCCEEDED(hr))
		{
			debugController->EnableDebugLayer();
			debugController->Release();
		}
		else LogString(std::format("D3D12GetDebugInterface returned {}, continuing DirectX12 Initialization without D3D12 debug layers. DXGI Debug layers might still be accessible", hr));

		factoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
	}

	//
	// Create DXGI Factory v6
	//

	hr = CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&dxgiFactory));
	if (FAILED(hr))
	{
		LogString(std::format("CreateDXGIFactory2 returned {}, returning with status 0x{:X}", hr, MGE_DX12_CREATE_DXGI_FACTORY_FAILED));
		return MGE_DX12_CREATE_DXGI_FACTORY_FAILED;
	}

	//
	// Construct DX12 Feature levels
	//

	D3D_FEATURE_LEVEL featureLevels[5] = {};
	UINT featureLevelCount = 0;

	switch (device->APIMajorVersion)
	{
	case 11:
	{
		switch (device->APIMinorVersion)
		{
		case 0:
		{
			featureLevels[0] = D3D_FEATURE_LEVEL_11_0;
			featureLevelCount = 1;
			break;
		}
		case 1:
		{
			featureLevels[0] = D3D_FEATURE_LEVEL_11_1;
			featureLevels[1] = D3D_FEATURE_LEVEL_11_0;
			featureLevelCount = 2;
			break;
		}
		default: return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
		};
		break;
	}
	case 12:
	{
		switch (device->APIMinorVersion)
		{
		case 0:
		{
			featureLevels[0] = D3D_FEATURE_LEVEL_12_0;
			featureLevels[1] = D3D_FEATURE_LEVEL_11_1;
			featureLevels[2] = D3D_FEATURE_LEVEL_11_0;
			featureLevelCount = 3;
			break;
		}
		case 1:
		{
			featureLevels[0] = D3D_FEATURE_LEVEL_12_1;
			featureLevels[1] = D3D_FEATURE_LEVEL_12_0;
			featureLevels[2] = D3D_FEATURE_LEVEL_11_1;
			featureLevels[3] = D3D_FEATURE_LEVEL_11_0;
			featureLevelCount = 4;
			break;
		}
		case 2:
		{
			featureLevels[0] = D3D_FEATURE_LEVEL_12_2;
			featureLevels[1] = D3D_FEATURE_LEVEL_12_1;
			featureLevels[2] = D3D_FEATURE_LEVEL_12_0;
			featureLevels[3] = D3D_FEATURE_LEVEL_11_1;
			featureLevels[4] = D3D_FEATURE_LEVEL_11_0;
			featureLevelCount = 5;
			break;
		}
		default: return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
		};
		break;
	}
	default: return MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION;
	};

	D3D_FEATURE_LEVEL selectedFeatureLevel = {};

	//
	// Enumerate DXGI Adapters and select the best one. A DXGI Adapter represents a GPU
	//

	ComPtr<IDXGIAdapter1> adapter = nullptr;

	for (UINT i = 0;; i++)
	{
		hr = dxgiFactory->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));

		if (FAILED(hr)) break;

		DXGI_ADAPTER_DESC1 desc;
		hr = adapter->GetDesc1(&desc);
		if (FAILED(hr))
		{
			LogString(std::format("IDXGIAdapter1::GetDesc1 returned {}, returning with status 0x{:X}", hr, MGE_DX12_GET_ADAPTER_DESC1_FAILED));
			return MGE_DX12_GET_ADAPTER_DESC1_FAILED;
		}

		if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
		{
			adapter.Reset();
			adapter = nullptr;
			continue;
		}

		bool supported = false;

		for (UINT j = 0; j < featureLevelCount; j++)
		{
			if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), featureLevels[j], __uuidof(ID3D12Device), nullptr)))
			{
				selectedFeatureLevel = featureLevels[j];
				supported = true;
				break;
			}
		}

		if (supported) break;

		adapter.Reset();
		adapter = nullptr;
	}

	if (!adapter)
	{
		LogString(std::format("Failed to find a suitable DXGI Adapter, status code: {}, returning with status 0x{:X}", hr, MGE_DX12_NO_SUITABLE_ADAPTER_FOUND));
		return MGE_DX12_NO_SUITABLE_ADAPTER_FOUND;
	}

	//
	// Create D3D12Device
	//

	hr = D3D12CreateDevice(adapter.Get(), selectedFeatureLevel, IID_PPV_ARGS(&d3d12Device));
	if (FAILED(hr))
	{
		LogString(std::format("CreateD3D12Device returned {}, returning with status 0x{:X}", hr, MGE_DX12_CREATE_D3D12_DEVICE_FAILED));
		return MGE_DX12_CREATE_D3D12_DEVICE_FAILED;
	}

	//
	// Check if the selected feature level matches the requested, if it's lower, print a warning
	//

	if (selectedFeatureLevel != featureLevels[0])
	{
		size_t selectedMajor = 0;
		size_t selectedMinor = 0;

		switch (selectedFeatureLevel)
		{
		case D3D_FEATURE_LEVEL_11_0: selectedMajor = 11; selectedMinor = 0; break;
		case D3D_FEATURE_LEVEL_11_1: selectedMajor = 11; selectedMinor = 1; break;
		case D3D_FEATURE_LEVEL_12_0: selectedMajor = 12; selectedMinor = 0; break;
		case D3D_FEATURE_LEVEL_12_1: selectedMajor = 12; selectedMinor = 1; break;
		};

		LogString(std::format("Preferred DX12 feature level {}_{} was not supported, using latest supported {}_{} instead", device->APIMajorVersion, device->APIMinorVersion, selectedMajor, selectedMinor), LOG_LEVEL_WARNING);
	}

	//
	// Create D3D12 Info Queue and register the message callback
	//

	if (device->debugLayers)
	{
		hr = d3d12Device.As(&d3d12InfoQueue);
		if (FAILED(hr))
		{
			LogString(std::format("Failed to query ID3D12Device as ID3D12InfoQueue1: {}, returning with status 0x{:X}", hr, MGE_DX12_QUERY_INTERFACE_FAILED));
			return MGE_DX12_QUERY_INTERFACE_FAILED;
		}

		hr = d3d12InfoQueue->RegisterMessageCallback(D3D12DebugCallback, D3D12_MESSAGE_CALLBACK_FLAG_NONE, device->debugOutput, &msgCallbackCookie);
		if (FAILED(hr))
		{
			LogString(std::format("Failed to register a message callback: {}, returning with status 0x{:X}", hr, MGE_DX12_REGISTER_MESSAGE_CALLBACK_FAILED));
			return MGE_DX12_REGISTER_MESSAGE_CALLBACK_FAILED;
		}
	}

	//
	// Create D3D12 Command Queue
	//

	D3D12_COMMAND_QUEUE_DESC cmdQueueDesc = {};
	cmdQueueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	cmdQueueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	cmdQueueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	cmdQueueDesc.NodeMask = 0;

	hr = d3d12Device->CreateCommandQueue(&cmdQueueDesc, IID_PPV_ARGS(&d3d12CommandQueue));
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12Device::CreateCommandQueue returned {}, returning with status 0x{:X}", hr, MGE_DX12_CREATE_COMMAND_QUEUE_FAILED));
		return MGE_DX12_CREATE_COMMAND_QUEUE_FAILED;
	}

	frames.resize(device->renderProps.framesInFlight);

	//
	// Create D3D12 Command Allocators for each frame-in-flight descriptor
	//

	for (size_t i = 0; i < device->renderProps.framesInFlight; i++)
	{
		hr = d3d12Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&frames[i].d3d12CommandAllocator));

		if (FAILED(hr))
		{
			LogString(std::format("ID3D12Device::CreateCommandAllocator for index {} returned {}, returning with status 0x{:X}", i, hr, MGE_DX12_CREATE_COMMAND_ALLOCATOR_FAILED));
			return MGE_DX12_CREATE_COMMAND_ALLOCATOR_FAILED;
		}
	}

	//
	// Create D3D12 Command Lists for each frame-in-flight descriptor
	//

	for (size_t i = 0; i < device->renderProps.framesInFlight; i++)
	{
		hr = d3d12Device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, frames[i].d3d12CommandAllocator.Get(), nullptr, IID_PPV_ARGS(&frames[i].d3d12CommandList));

		if (FAILED(hr))
		{
			LogString(std::format("ID3D12Device::CreateCommandList for index {} returned {}, returning with status 0x{:X}", i, hr, MGE_DX12_CREATE_COMMAND_LIST_FAILED));
			return MGE_DX12_CREATE_COMMAND_LIST_FAILED;
		}

		// Close the command list for now
		hr = frames[i].d3d12CommandList->Close();
		if (FAILED(hr))
		{
			LogString(std::format("ID3D12CommandList::Close for index {} returned {}, returning with status 0x{:X}", i, hr, MGE_DX12_CLOSE_COMMAND_LIST_FAILED));
			return MGE_DX12_CLOSE_COMMAND_LIST_FAILED;
		}
	}

	//
	// Create a D3D12 Fence for the command lists/allocators and the fence event
	//

	hr = d3d12Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&d3d12CommandFence));

	if (FAILED(hr))
	{
		LogString(std::format("ID3D12Device::CreateFence returned {}, returning with status 0x{:X}", hr, MGE_DX12_CREATE_FENCE_FAILED));
		return MGE_DX12_CREATE_FENCE_FAILED;
	}

	fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);

	if (!fenceEvent)
	{
		LogString(std::format("CreateEventW returned {}, returning with status 0x{:X}", GetLastError(), MGE_WIN32_CREATE_EVENT_FAILED));
		return MGE_WIN32_CREATE_EVENT_FAILED;
	}

	//
	// Create DXGI Swap Chain
	//

	ComPtr<IDXGISwapChain1> tmpSwapChain; // Create a temporary swapchain v1 to query a v3

	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	swapChainDesc.Width = device->renderProps.surfaceResolution.x;
	swapChainDesc.Height = device->renderProps.surfaceResolution.y;
	swapChainDesc.Format = ConvertMGEFormatToDXGIFormat(device->renderProps.surfaceFormat);
	swapChainDesc.Stereo = FALSE;
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.SampleDesc.Quality = 0;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = device->renderProps.swapchainBufferCount;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	swapChainDesc.Flags = 0;

	if (device->renderProps.presentMode == PRESENT_MODE_IMMEDIATE) swapChainDesc.Flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

	hr = dxgiFactory->CreateSwapChainForHwnd(d3d12CommandQueue.Get(), device->hWnd, &swapChainDesc, nullptr, nullptr, &tmpSwapChain); // Can specify either the d3d12Device or d3d12CommandQueue as the device
	if (FAILED(hr))
	{
		LogString(std::format("IDXGIFactory6::CreateSwapChainForHwnd returned {}, returning with status 0x{:X}", hr, MGE_DX12_CREATE_SWAP_CHAIN_FAILED));
		return MGE_DX12_CREATE_SWAP_CHAIN_FAILED;
	}

	hr = tmpSwapChain.As(&dxgiSwapChain);
	if (FAILED(hr))
	{
		LogString(std::format("Querying IDXGISwapChain as IDXGISwapChain3 returned {}, returning with status 0x{:X}", hr, MGE_DX12_CREATE_SWAP_CHAIN_FAILED));
		return MGE_DX12_CREATE_SWAP_CHAIN_FAILED;
	}

	hr = dxgiFactory->MakeWindowAssociation(device->hWnd, DXGI_MWA_NO_ALT_ENTER);
	if (FAILED(hr))
	{
		LogString(std::format("Disabling DXGI from handling Alt+Enter returned {}, returning with status 0x{:X}", hr, MGE_DX12_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED));
		return MGE_DX12_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED;
	}

	currentBackBufferIndex = dxgiSwapChain->GetCurrentBackBufferIndex();

	//
	// Create D3D12 RTV Descriptor Heap
	//
	
	D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
	rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	rtvHeapDesc.NumDescriptors = device->renderProps.swapchainBufferCount;
	rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

	hr = d3d12Device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&d3d12RTVDescriptorHeap));
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12Device::CreateDescriptorHeap returned {}, returning with status 0x{:X}", hr, MGE_DX12_CREATE_RTV_DESCRIPTOR_HEAP_FAILED));
		return MGE_DX12_CREATE_RTV_DESCRIPTOR_HEAP_FAILED;
	}

	rtvDescriptorSize = d3d12Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

	//
	// Retrieve the swapchain backbuffers and create RTVs for each one
	//

	backBuffers.resize(device->renderProps.swapchainBufferCount, DX12BackBufferResource{.backBuffer = nullptr, .currentBackBufferResourceState = D3D12_RESOURCE_STATE_PRESENT, .fenceValue = 0});

	MGE_STATUS mgeStatus = CreateBackBufferResources(device);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	//
	// If using a depth buffer, create it and the DSV
	//

	if (device->renderProps.useDepthBuffer)
	{
		// Also create the descriptor heap for the depth buffer

		D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
		dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		dsvHeapDesc.NumDescriptors = static_cast<UINT>(device->renderProps.swapchainBufferCount);
		dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

		hr = d3d12Device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&d3d12DSVDescriptorHeap));
		if (FAILED(hr))
		{
			LogString(std::format("ID3D12Device::CreateDescriptorHeap returned {}, returning with status 0x{:X}", hr, MGE_DX12_CREATE_DSV_DESCRIPTOR_HEAP_FAILED));
			return MGE_DX12_CREATE_DSV_DESCRIPTOR_HEAP_FAILED;
		}

		mgeStatus = CreateDepthBuffers(device);
		if (MGE_ERROR(mgeStatus)) return mgeStatus;
	}

	//
	// Open the first command list/allocator for initialization commands
	//

	DX12FrameResource* frame = &frames[currentFrameIdx];

	hr = frame->d3d12CommandAllocator->Reset();
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandAllocator::Reset returned {}, returning with status 0x{:X}", hr, MGE_DX12_RESET_COMMAND_ALLOCATOR_FAILED));
		return MGE_DX12_RESET_COMMAND_ALLOCATOR_FAILED;
	}

	hr = frame->d3d12CommandList->Reset(frame->d3d12CommandAllocator.Get(), nullptr);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandList::Reset returned {}, returning with status 0x{:X}", hr, MGE_DX12_RESET_COMMAND_LIST_FAILED));
		return MGE_DX12_RESET_COMMAND_LIST_FAILED;
	}

	//
	// Create the viewport and the scissor rect
	//

	d3d12Viewport = {};
	d3d12Viewport.TopLeftX = 0.0f;
	d3d12Viewport.TopLeftY = 0.0f;
	d3d12Viewport.Width = static_cast<float>(device->renderProps.surfaceResolution.x);
	d3d12Viewport.Height = static_cast<float>(device->renderProps.surfaceResolution.y);
	d3d12Viewport.MinDepth = 0.0f;
	d3d12Viewport.MaxDepth = 1.0f;

	d3d12ScissorRect.left = 0;
	d3d12ScissorRect.top = 0;
	d3d12ScissorRect.right = device->renderProps.surfaceResolution.x;
	d3d12ScissorRect.bottom = device->renderProps.surfaceResolution.y;

	//
	// Bind the viewport and scissor rect
	//

	frame->d3d12CommandList->RSSetViewports(1, &d3d12Viewport);
	frame->d3d12CommandList->RSSetScissorRects(1, &d3d12ScissorRect);

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::CreateBackBufferResources(GraphicsDevice* device)
{
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = d3d12RTVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();

	for (size_t i = 0; i < device->renderProps.swapchainBufferCount; i++)
	{
		HRESULT hr = dxgiSwapChain->GetBuffer(static_cast<UINT>(i), IID_PPV_ARGS(&backBuffers[i].backBuffer));
		if (FAILED(hr))
		{
			LogString(std::format("IDXGISwapChain3::GetBuffer for backbuffer index {} returned {}, returning with status 0x{:X}", i, hr, MGE_DX12_SWAPCHAIN_GET_BUFFER_FAILED));
			return MGE_DX12_SWAPCHAIN_GET_BUFFER_FAILED;
		}

		d3d12Device->CreateRenderTargetView(backBuffers[i].backBuffer.Get(), nullptr, rtvHandle);

		rtvHandle.ptr += rtvDescriptorSize;
	}

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::CreateDepthBuffers(GraphicsDevice* device)
{
	dsvDescriptorSize = d3d12Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHeapPtr = d3d12DSVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();

	//
	// Create the depth buffer and the DSV for each frame resource
	//

	D3D12_CLEAR_VALUE depthClearValue = {};
	depthClearValue.Format = ConvertMGEFormatToDXGIFormat(device->renderProps.depthBufferFormat);
	depthClearValue.DepthStencil.Depth = device->renderProps.depthBufferClearValue;
	depthClearValue.DepthStencil.Stencil = 0;

	D3D12_HEAP_PROPERTIES heapProperties = {};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

	D3D12_RESOURCE_DESC depthBufferDesc = {};
	depthBufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	depthBufferDesc.Width = device->renderProps.surfaceResolution.x;
	depthBufferDesc.Height = device->renderProps.surfaceResolution.y;
	depthBufferDesc.DepthOrArraySize = 1;
	depthBufferDesc.MipLevels = 1;
	depthBufferDesc.Format = ConvertMGEFormatToDXGIFormat(device->renderProps.depthBufferFormat);
	depthBufferDesc.SampleDesc.Count = 1;
	depthBufferDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	depthBufferDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	for (size_t i = 0; i < device->renderProps.swapchainBufferCount; i++)
	{
		HRESULT hr = d3d12Device->CreateCommittedResource(&heapProperties, D3D12_HEAP_FLAG_NONE, &depthBufferDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClearValue, IID_PPV_ARGS(&backBuffers[i].depthBuffer));
		if (FAILED(hr))
		{
			LogString(std::format("ID3D12Device::CreateCommitedResource for index {} returned {}, returning with status 0x{:X}", i, hr, MGE_DX12_CREATE_COMMITED_RESOURCE_FAILED));
			return MGE_DX12_CREATE_COMMITED_RESOURCE_FAILED;
		}

		d3d12Device->CreateDepthStencilView(backBuffers[i].depthBuffer.Get(), nullptr, dsvHeapPtr);

		dsvHeapPtr.ptr += dsvDescriptorSize;
	}

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::ReleaseBackend(GraphicsDevice* device)
{
	// Wait for the GPU to finish executing every command list before shutdown

	if (d3d12CommandQueue && d3d12CommandFence && fenceEvent)
	{
		return WaitForDeviceIdle(device);
	}

	// Unregister the message callback
	
	if (device->debugLayers && d3d12InfoQueue && msgCallbackCookie)
	{
		d3d12InfoQueue->UnregisterMessageCallback(msgCallbackCookie);
		msgCallbackCookie = 0;
	}

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Display and Command management

MGE_STATUS DirectX12Backend::WaitForDeviceIdle(GraphicsDevice* device)
{
	uint64_t fenceValue = nextFenceValue++;

	HRESULT hr = d3d12CommandQueue->Signal(d3d12CommandFence.Get(), fenceValue);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandQueue::Signal returned {}, returning with status 0x{:X}", hr, MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED));
		return MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED;
	}

	hr = d3d12CommandFence->SetEventOnCompletion(fenceValue, fenceEvent);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12Fence::SetEventOnCompletion returned {}, returning with status 0x{:X}", hr, MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED));
		return MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED;
	}

	DWORD waitRes = WaitForSingleObject(fenceEvent, INFINITE);
	if (waitRes != WAIT_OBJECT_0)
	{
		LogString(std::format("WaitForSingleObject returned {}, returning with status 0x{:X}", waitRes, MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED));
		return MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED;
	}

	if (d3d12CommandFence->GetCompletedValue() == UINT64_MAX) return MGE_DEVICE_REMOVED;

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::BeginCommandBuffer(GraphicsDevice* device)
{
	//
	// Get the current frame descriptor
	//

	DX12FrameResource* frame = &frames[currentFrameIdx];
	HRESULT hr;

	//
	// Check whether the command list has finished being executed or not
	//

	if (frame->fenceValue != 0)
	{
		uint64_t completedValue = d3d12CommandFence->GetCompletedValue();
		if (completedValue == UINT64_MAX) return MGE_DEVICE_REMOVED;

		if (completedValue < frame->fenceValue)
		{
			// Command list is busy, wait for it to free up
			hr = d3d12CommandFence->SetEventOnCompletion(frame->fenceValue, fenceEvent);
			if (FAILED(hr))
			{
				LogString(std::format("ID3D12CommandFence::SetEventOnCompletion returned {}, returning with status 0x{:X}", hr, MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED));
				return MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED;
			}

			DWORD waitRes = WaitForSingleObject(fenceEvent, INFINITE);
			if (waitRes != WAIT_OBJECT_0)
			{
				LogString(std::format("WaitForSingleObject returned {}, returning with status 0x{:X}", waitRes, MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED));
				return MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED;
			}

			if (d3d12CommandFence->GetCompletedValue() == UINT64_MAX) return MGE_DEVICE_REMOVED;
		}
	}

	//
	// Reset the command allocator and list
	//

	hr = frame->d3d12CommandAllocator->Reset();
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandAllocator::Reset returned {}, returning with status 0x{:X}", hr, MGE_DX12_RESET_COMMAND_ALLOCATOR_FAILED));
		return MGE_DX12_RESET_COMMAND_ALLOCATOR_FAILED;
	}

	hr = frame->d3d12CommandList->Reset(frame->d3d12CommandAllocator.Get(), nullptr);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandList::Reset returned {}, returning with status 0x{:X}", hr, MGE_DX12_RESET_COMMAND_LIST_FAILED));
		return MGE_DX12_RESET_COMMAND_LIST_FAILED;
	}

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::BeginFrame(GraphicsDevice* device)
{
	//
	// Get the current frame descriptor and the backbuffer descriptor
	//

	currentBackBufferIndex = dxgiSwapChain->GetCurrentBackBufferIndex(); // Reacquire the current back buffer index

	DX12BackBufferResource* backBuffer = &backBuffers[currentBackBufferIndex];
	DX12FrameResource* frame = &frames[currentFrameIdx];
	HRESULT hr;

	//
	// Check whether the back buffer is free to use or is in use by the GPU
	// This is required, even though BeginCommandBuffer already does it, because the backBuffer->fenceValue might not be the same as frame->fenceValue, especially if the backbuffer count != frames-in-flight count
	//

	if (backBuffer->fenceValue != 0)
	{
		uint64_t completedValue = d3d12CommandFence->GetCompletedValue();
		if (completedValue == UINT64_MAX) return MGE_DEVICE_REMOVED;

		if (completedValue < backBuffer->fenceValue)
		{
			// Command list is busy, wait for it to free up
			hr = d3d12CommandFence->SetEventOnCompletion(backBuffer->fenceValue, fenceEvent);
			if (FAILED(hr))
			{
				LogString(std::format("ID3D12CommandFence::SetEventOnCompletion returned {}, returning with status 0x{:X}", hr, MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED));
				return MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED;
			}

			DWORD waitRes = WaitForSingleObject(fenceEvent, INFINITE);
			if (waitRes != WAIT_OBJECT_0)
			{
				LogString(std::format("WaitForSingleObject returned {}, returning with status 0x{:X}", waitRes, MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED));
				return MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED;
			}

			if (d3d12CommandFence->GetCompletedValue() == UINT64_MAX) return MGE_DEVICE_REMOVED;
		}
	}

	//
	// If needed, transition the current backbuffer state from PRESENT to RENDER_TARGET
	//

	if (backBuffer->currentBackBufferResourceState != D3D12_RESOURCE_STATE_RENDER_TARGET)
	{
		D3D12_RESOURCE_BARRIER barrier = {};
		barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
		barrier.Transition.pResource = backBuffer->backBuffer.Get();
		barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		barrier.Transition.StateBefore = backBuffer->currentBackBufferResourceState;
		barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;

		frame->d3d12CommandList->ResourceBarrier(1, &barrier);
		backBuffer->currentBackBufferResourceState = D3D12_RESOURCE_STATE_RENDER_TARGET;
	}

	//
	// Set the RTV and DSV
	//

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = d3d12RTVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	rtvHandle.ptr += currentBackBufferIndex * rtvDescriptorSize;

	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = {};

	if (device->renderProps.useDepthBuffer)
	{
		dsvHandle = d3d12DSVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
		dsvHandle.ptr += currentBackBufferIndex * dsvDescriptorSize;
	}

	frame->d3d12CommandList->OMSetRenderTargets(1, &rtvHandle, FALSE, device->renderProps.useDepthBuffer ? &dsvHandle : nullptr);

	//
	// Set the Viewport and Scissor rect
	//

	frame->d3d12CommandList->RSSetViewports(1, &d3d12Viewport);
	frame->d3d12CommandList->RSSetScissorRects(1, &d3d12ScissorRect);

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::Present(GraphicsDevice* device)
{
	//
	// Get the current frame descriptor and backbuffer descriptor
	//

	DX12FrameResource* frame = &frames[currentFrameIdx];
	DX12BackBufferResource* backBuffer = &backBuffers[currentBackBufferIndex];

	//
	// If needed, transition the backbuffer state from RENDER_TARGET to PRESENT
	//

	if (backBuffer->currentBackBufferResourceState != D3D12_RESOURCE_STATE_PRESENT)
	{
		D3D12_RESOURCE_BARRIER barrier = {};
		barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
		barrier.Transition.pResource = backBuffer->backBuffer.Get();
		barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		barrier.Transition.StateBefore = backBuffer->currentBackBufferResourceState;
		barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;

		frame->d3d12CommandList->ResourceBarrier(1, &barrier);
		backBuffer->currentBackBufferResourceState = D3D12_RESOURCE_STATE_PRESENT;
	}

	//
	// Execute the command list
	//

	MGE_STATUS status = ExecuteCommandList(device);
	if (MGE_ERROR(status)) return status;

	backBuffer->fenceValue = frame->fenceValue;
	currentFrameIdx = (currentFrameIdx + 1) % device->renderProps.framesInFlight;

	//
	// Call IDXGISwapChain3::Present
	//

	UINT syncInterval = 0;
	UINT presentFlags = 0;

	switch (device->renderProps.presentMode)
	{
	case PRESENT_MODE_FIFO:
	{
		syncInterval = 1;
		break;
	}
	case PRESENT_MODE_IMMEDIATE:
	{
		syncInterval = 0;
		presentFlags = DXGI_PRESENT_ALLOW_TEARING;
		break;
	}
	default:
	{
		// Fallback to FIFO by default
		syncInterval = 1;
		break;
	}
	}

	HRESULT hr = dxgiSwapChain->Present(syncInterval, presentFlags);
	if (hr != DXGI_STATUS_OCCLUDED && FAILED(hr))
	{
		LogString(std::format("IDXGISwapChain3::Present returned {}, returning with status 0x{:X}", hr, MGE_DX12_SWAP_CHAIN_PRESENT_FAILED));
		return MGE_DX12_SWAP_CHAIN_PRESENT_FAILED;
	}

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::ExecuteInitCommands(GraphicsDevice* device)
{
	//
	// Get the current frame descriptor
	//

	DX12FrameResource* frame = &frames[currentFrameIdx];

	//
	// Close and execute the command list
	//

	HRESULT hr = frame->d3d12CommandList->Close();
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandList::Close returned {}, returning with status 0x{:X}", hr, MGE_DX12_CLOSE_COMMAND_LIST_FAILED));
		return MGE_DX12_CLOSE_COMMAND_LIST_FAILED;
	}

	ID3D12CommandList* commandLists[] = {
		frame->d3d12CommandList.Get()
	};

	d3d12CommandQueue->ExecuteCommandLists(1, commandLists);

	//
	// Signal the command fence
	//

	uint64_t fenceValue = nextFenceValue++;

	hr = d3d12CommandQueue->Signal(d3d12CommandFence.Get(), fenceValue);

	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandQueue::Signal returned {}, returning with status 0x{:X}", hr, MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED));
		return MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED;
	}

	//
	// Wait for the fence event
	//

	hr = d3d12CommandFence->SetEventOnCompletion(fenceValue, fenceEvent);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12Fence::SetEventOnCompletion returned {}, returning with status 0x{:X}", hr, MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED));
		return MGE_DX12_SET_FENCE_EVENT_ON_COMPLETION_FAILED;
	}

	DWORD waitRes = WaitForSingleObject(fenceEvent, INFINITE); // Intentionally block the CPU until the command list has been executed. This is important for the initialization command execution to ensure all resources are created and in the expected state. For regular command execution, we don't wait for the command list to be executed, we immediatelly setup the next command allocator & list for command recording to allow the CPU and the GPU to work at the same time instead of the CPU waiting for the GPU and vice versa

	if (waitRes != WAIT_OBJECT_0)
	{
		LogString(std::format("WaitForSingleObject returned {}, returning with status 0x{:X}", waitRes, MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED));
		return MGE_WIN32_WAIT_FOR_SINGLE_OBJECT_FAILED;
	}

	if (d3d12CommandFence->GetCompletedValue() == UINT64_MAX) return MGE_DEVICE_REMOVED;

	frame->fenceValue = fenceValue;

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize)
{
	// Ensure that the GPU is idle
	MGE_STATUS mgeStatus = WaitForDeviceIdle(device);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	// Update the surfaceResolution inside the device

	device->renderProps.surfaceResolution = { newSize.x, newSize.y };

	// Release all backbuffer resources
	for (size_t i = 0; i < device->renderProps.swapchainBufferCount; i++)
	{
		DX12BackBufferResource* backBuffer = &backBuffers[i];
		backBuffer->backBuffer.Reset();
		backBuffer->depthBuffer.Reset();

		*backBuffer = {};
	}

	// Resize the swapchain buffers

	UINT swapChainFlags = 0;
	if (device->renderProps.presentMode == PRESENT_MODE_IMMEDIATE)
		swapChainFlags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

	HRESULT hr = dxgiSwapChain->ResizeBuffers(0, newSize.x, newSize.y, DXGI_FORMAT_UNKNOWN, swapChainFlags);
	if (FAILED(hr))
	{
		LogString(std::format("IDXGISwapChain3::ResizeBuffers returned {}, returning with status 0x{:X}", hr, MGE_DX12_SWAPCHAIN_RESIZE_BUFFERS_FAILED));
		return MGE_DX12_SWAPCHAIN_RESIZE_BUFFERS_FAILED;
	}

	// Create RTVs for the new backbuffers

	mgeStatus = CreateBackBufferResources(device);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	for (size_t i = 0; i < device->renderProps.swapchainBufferCount; i++)
	{
		DX12BackBufferResource* backBuffer = &backBuffers[i];
		backBuffer->currentBackBufferResourceState = D3D12_RESOURCE_STATE_PRESENT;
		backBuffer->fenceValue = 0;
	}

	currentBackBufferIndex = dxgiSwapChain->GetCurrentBackBufferIndex();

	// If using depth buffers, recreate them and their DSVs

	if (device->renderProps.useDepthBuffer)
	{
		mgeStatus = CreateDepthBuffers(device);
		if (MGE_ERROR(mgeStatus)) return mgeStatus;
	}

	// Update the viewport and scissor rect values

	d3d12Viewport.Width = static_cast<float>(newSize.x);
	d3d12Viewport.Height = static_cast<float>(newSize.y);

	d3d12ScissorRect.right = newSize.x;
	d3d12ScissorRect.bottom = newSize.y;

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::ExecuteCommandList(GraphicsDevice* device)
{
	//
	// Get the current frame descriptor
	//

	DX12FrameResource* frame = &frames[currentFrameIdx];

	//
	// Close and execute the command list
	//

	HRESULT hr = frame->d3d12CommandList->Close();
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandList::Close returned {}, returning with status 0x{:X}", hr, MGE_DX12_CLOSE_COMMAND_LIST_FAILED));
		return MGE_DX12_CLOSE_COMMAND_LIST_FAILED;
	}

	ID3D12CommandList* commandLists[] = {
		frame->d3d12CommandList.Get()
	};

	d3d12CommandQueue->ExecuteCommandLists(1, commandLists);

	//
	// Signal the command queue with the fence value, but do not wait for the fence.
	//

	uint64_t fenceValue = nextFenceValue++;

	hr = d3d12CommandQueue->Signal(d3d12CommandFence.Get(), fenceValue);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D12CommandQueue::Signal returned {}, returning with status 0x{:X}", hr, MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED));
		return MGE_DX12_SIGNAL_COMMAND_FENCE_FAILED;
	}

	frame->fenceValue = fenceValue;

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Rendering functions

MGE_STATUS DirectX12Backend::ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32)
{
	//
	// Normalize the clear color and store it into a DX12 expected format
	//

	glm::vec4 normalizedColor = glm::vec4(clearColorRGBA32) / 255.0f;

	const FLOAT clearColor[] = {
		normalizedColor.r,
		normalizedColor.g,
		normalizedColor.b,
		normalizedColor.a
	};

	//
	// Clear the Render Target View
	//

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = d3d12RTVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	rtvHandle.ptr += currentBackBufferIndex * rtvDescriptorSize;

	frames[currentFrameIdx].d3d12CommandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

	return MGE_SUCCESS;
}

MGE_STATUS DirectX12Backend::ClearDepthBuffer(GraphicsDevice* device)
{
	//
	// Clear the Depth Stencil View
	//

	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = d3d12DSVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	dsvHandle.ptr += currentBackBufferIndex * dsvDescriptorSize;

	frames[currentFrameIdx].d3d12CommandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, device->renderProps.depthBufferClearValue, 0, 0, nullptr);

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Utility functions

void CALLBACK DirectX12Backend::D3D12DebugCallback(D3D12_MESSAGE_CATEGORY category, D3D12_MESSAGE_SEVERITY severity, D3D12_MESSAGE_ID id, LPCSTR desc, void* ctx)
{
	FILE* file = reinterpret_cast<FILE*>(ctx);

	LogLevel logLevel = {};

	switch (severity)
	{
	case D3D12_MESSAGE_SEVERITY_CORRUPTION: 
	case D3D12_MESSAGE_SEVERITY_ERROR: logLevel = LOG_LEVEL_ERROR; break;
	case D3D12_MESSAGE_SEVERITY_WARNING: logLevel = LOG_LEVEL_WARNING; break;
	case D3D12_MESSAGE_SEVERITY_INFO: 
	case D3D12_MESSAGE_SEVERITY_MESSAGE: logLevel = LOG_LEVEL_INFO; break;
	default: logLevel = LOG_LEVEL_ERROR;
	};

	if (!file)
	{
		LogString(desc, logLevel, LOG_OUTPUT_TYPE_DEFAULT);
		return;
	}
	else if (file == stdout || file == stderr)
	{
		LogString(desc, logLevel, LOG_OUTPUT_TYPE_STDIO);
		return;
	}
	else
	{
		LogString(desc, logLevel, LOG_OUTPUT_TYPE_FILE, file);
		return;
	}
}

#pragma endregion