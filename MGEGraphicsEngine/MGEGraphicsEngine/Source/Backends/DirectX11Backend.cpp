#include <Private\Backends\DirectX11Backend.hpp>

#include <Private\Utility\Logger.hpp>

using namespace MGE;

DXGI_FORMAT ConvertMGEFormatToDXGIFormat(MGE::MGE_FORMAT format);

#pragma region DirectX11 Initialization

MGE_STATUS DirectX11Backend::InitializeBackend(GraphicsDevice* device)
{
	//
	// Create D3D11 Device
	//

	// If debug layers are enabled, add the debug flag to the device flags
	UINT deviceFlags = 0;
	if (device->debugLayers)
	{
		deviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
	}

	//
	// Select the feature level
	// Start with the preferred feature level specified in device->APIMajor/MinorVersion
	// If not supported, choose a lower level and report a warning
	//

	D3D_FEATURE_LEVEL featureLevels[4] = {};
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
		case 2: return MGE_UNSUPPORTED_GRAPHICS_API_VERSION;
		default: return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
		};
		break;
	}
	default: return MGE_UNKNOWN_GRAPHICS_API_MAJOR_VERSION;
	}

	D3D_FEATURE_LEVEL selectedFeatureLevel = {};

	// Create the D3D11 device
	HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, deviceFlags, featureLevels, featureLevelCount, D3D11_SDK_VERSION, &d3d11Device, &selectedFeatureLevel, &d3d11DeviceContext);
	if (FAILED(hr))
	{
		LogString(std::format("D3D11CreateDevice returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_DEVICE_FAILED));
		return MGE_DX11_CREATE_DEVICE_FAILED;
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
		};

		LogString(std::format("Preferred DX11 feature level {}_{} was not supported, using latest supported {}_{} instead", device->APIMajorVersion, device->APIMinorVersion, selectedMajor, selectedMinor), LOG_LEVEL_WARNING);
	}

	//
	// If using debug layers get the D3D11 Info Queue
	//

	if (device->debugLayers)
	{
		hr = d3d11Device.As(&d3d11InfoQueue);
		if (FAILED(hr))
		{
			LogString(std::format("Failed to query ID3D11Device as ID3D11InfoQueue: {}, returning with status 0x{:X}", hr, MGE_DX11_QUERY_INTERFACE_FAILED));
			return MGE_DX11_QUERY_INTERFACE_FAILED;
		}
	}

	//
	// Acquire DXGI Device, DXGI Adapter and DXGI Factory
	//

	hr = d3d11Device->QueryInterface(IID_PPV_ARGS(&dxgiDevice));
	if (FAILED(hr))
	{
		LogString(std::format("ID3D11Device::QueryInterface returned {}, returning with status 0x{:X}", hr, MGE_DX11_QUERY_INTERFACE_FAILED));
		return MGE_DX11_QUERY_INTERFACE_FAILED;
	}

	hr = dxgiDevice->GetAdapter(&dxgiAdapter);
	if (FAILED(hr))
	{
		LogString(std::format("IDXGIDevice::GetAdapter returned {}, returning with status 0x{:X}", hr, MGE_DX11_GET_ADAPTER_FAILED));
		return MGE_DX11_GET_ADAPTER_FAILED;
	}

	hr = dxgiAdapter->GetParent(IID_PPV_ARGS(&dxgiFactory));
	if (FAILED(hr))
	{
		LogString(std::format("IDXGIAdapter::GetParent returned {}, returning with status 0x{:X}", hr, MGE_DX11_GET_PARENT_FAILED));
		return MGE_DX11_GET_PARENT_FAILED;
	}

	//
	// Create DXGI Swapchain
	//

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

	ComPtr<IDXGISwapChain1> tmpSwapChain = nullptr;

	hr = dxgiFactory->CreateSwapChainForHwnd(d3d11Device.Get(), device->hWnd, &swapChainDesc, nullptr, nullptr, &tmpSwapChain);
	if (FAILED(hr))
	{
		LogString(std::format("IDXGIFactory2::CreateSwapChainForHwnd returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_SWAP_CHAIN_FAILED));
		return MGE_DX11_CREATE_SWAP_CHAIN_FAILED;
	}

	hr = tmpSwapChain.As(&dxgiSwapChain);
	if (FAILED(hr))
	{
		LogString(std::format("Querying IDXGISwapChain as IDXGISwapChain3 returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_SWAP_CHAIN_FAILED));
		return MGE_DX11_CREATE_SWAP_CHAIN_FAILED;
	}

	hr = dxgiFactory->MakeWindowAssociation(device->hWnd, DXGI_MWA_NO_ALT_ENTER);
	if (FAILED(hr))
	{
		LogString(std::format("Disabling DXGI from handling Alt+Enter returned {}, returning with status 0x{:X}", hr, MGE_DX11_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED));
		return MGE_DX11_DISABLING_AUTOMATIC_ALT_ENTER_HANDLING_FAILED;
	}

	//
	// Create backbuffer RTV
	//

	ComPtr<ID3D11Texture2D> backBuffer;
	hr = dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
	if (FAILED(hr))
	{
		LogString(std::format("IDXGISwapChain3::GetBuffer returned {}, returning with status 0x{:X}", hr, MGE_DX11_GET_BUFFER_FAILED));
		return MGE_DX11_GET_BUFFER_FAILED;
	}

	hr = d3d11Device->CreateRenderTargetView(backBuffer.Get(), nullptr, &d3d11RTV);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D11Device::CreateRenderTargetView returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_RENDER_TARGET_VIEW_FAILED));
		return MGE_DX11_CREATE_RENDER_TARGET_VIEW_FAILED;
	}

	// If using a depth buffer, create it
	if (device->renderProps.useDepthBuffer)
	{
		// Create the depth stencil buffer
		D3D11_TEXTURE2D_DESC depthDesc = {};

		depthDesc.Width = device->renderProps.surfaceResolution.x;
		depthDesc.Height = device->renderProps.surfaceResolution.y;
		depthDesc.MipLevels = 1;
		depthDesc.ArraySize = 1;
		depthDesc.Format = ConvertMGEFormatToDXGIFormat(device->renderProps.depthBufferFormat);
		depthDesc.SampleDesc.Count = 1;
		depthDesc.Usage = D3D11_USAGE_DEFAULT;
		depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

		hr = d3d11Device->CreateTexture2D(&depthDesc, nullptr, &d3d11DepthBuffer);
		if (FAILED(hr))
		{
			LogString(std::format("ID3D11Device::CreateTexture2D returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_TEXTURE_2D_FAILED));
			return MGE_DX11_CREATE_TEXTURE_2D_FAILED;
		}

		// Create a depth-stencil view

		hr = d3d11Device->CreateDepthStencilView(d3d11DepthBuffer.Get(), nullptr, &d3d11DepthStencilView);
		if (FAILED(hr))
		{
			LogString(std::format("ID3D11Device::CreateDepthStencilView returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_DEPTH_STENCIL_VIEW_FAILED));
			return MGE_DX11_CREATE_DEPTH_STENCIL_VIEW_FAILED;
		}
	}

	//
	// Create the viewport
	//

	D3D11_VIEWPORT viewport = {};

	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;
	viewport.Width = static_cast<float>(device->renderProps.surfaceResolution.x);
	viewport.Height = static_cast<float>(device->renderProps.surfaceResolution.y);
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;

	d3d11DeviceContext->RSSetViewports(1, &viewport);

	//
	// Bind the render targets
	//

	d3d11DeviceContext->OMSetRenderTargets(1, d3d11RTV.GetAddressOf(), device->renderProps.useDepthBuffer ? d3d11DepthStencilView.Get() : nullptr);

	return MGE_SUCCESS;
}

MGE_STATUS DirectX11Backend::ReleaseBackend(GraphicsDevice* device)
{
	// Nothing to do here as ComPtr automatically clean themselves up

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Display and Command management

MGE_STATUS DirectX11Backend::WaitForDeviceIdle(GraphicsDevice* device)
{
	D3D11_QUERY_DESC queryDesc = {};
	queryDesc.Query = D3D11_QUERY_EVENT;

	ComPtr<ID3D11Query> query;
	
	HRESULT hr = d3d11Device->CreateQuery(&queryDesc, &query);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D11Device::CreateQuery returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_QUERY_FAILED));
		return MGE_DX11_CREATE_QUERY_FAILED;
	}

	d3d11DeviceContext->End(query.Get());
	d3d11DeviceContext->Flush();

	while (d3d11DeviceContext->GetData(query.Get(), nullptr, 0, 0) == S_FALSE) Sleep(0);

	return MGE_SUCCESS;
}

MGE_STATUS DirectX11Backend::BeginCommandBuffer(GraphicsDevice* device)
{
	// Nothing to do here...
	return MGE_SUCCESS;
}

MGE_STATUS DirectX11Backend::BeginFrame(GraphicsDevice* device)
{
	// Nothing to do here...
	return MGE_SUCCESS;
}

MGE_STATUS DirectX11Backend::Present(GraphicsDevice* device)
{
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
		if (hr == DXGI_ERROR_DEVICE_REMOVED)
		{
			HRESULT reason = d3d11Device->GetDeviceRemovedReason();
			return MGE_DEVICE_REMOVED;
		}

		LogString(std::format("IDXGISwapChain::Present returned {}, returning with status 0x{:X}", hr, MGE_DX11_PRESENT_FAILED));
		return MGE_DX11_PRESENT_FAILED;
	}

	// Log all D3D11 messages
	FlushD3D11InfoQueue(device);

	return MGE_SUCCESS;
}

MGE_STATUS DirectX11Backend::ExecuteInitCommands(GraphicsDevice*)
{
	// Nothing to do here...
	return MGE_SUCCESS;
}

MGE_STATUS DirectX11Backend::ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize)
{
	// Unset the old RTV
	d3d11DeviceContext->OMSetRenderTargets(0, nullptr, nullptr);

	// Clear the ComPtrs associated with the swapchain

	d3d11RTV.Reset();
	d3d11DepthStencilView.Reset();
	d3d11DepthBuffer.Reset();

	// Resize the swapchain buffers

	UINT swapchainFlags = 0;
	if (device->renderProps.presentMode == PRESENT_MODE_IMMEDIATE) swapchainFlags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
	
	HRESULT hr = dxgiSwapChain->ResizeBuffers(0, newSize.x, newSize.y, DXGI_FORMAT_UNKNOWN, swapchainFlags);
	if (FAILED(hr))
	{
		LogString(std::format("IDXGISwapChain3::ResizeBuffers returned {}, returning with status 0x{:X}", hr, MGE_DX11_SWAPCHAIN_RESIZE_BUFFERS_FAILED));
		return MGE_DX11_SWAPCHAIN_RESIZE_BUFFERS_FAILED;
	}

	// Create the new RTV

	ComPtr<ID3D11Texture2D> backBuffer;

	hr = dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
	if (FAILED(hr))
	{
		LogString(std::format("IDXGISwapChain3::GetBuffer returned {}, returning with status 0x{:X}", hr, MGE_DX11_GET_BUFFER_FAILED));
		return MGE_DX11_GET_BUFFER_FAILED;
	}

	hr = d3d11Device->CreateRenderTargetView(backBuffer.Get(), nullptr, &d3d11RTV);
	if (FAILED(hr))
	{
		LogString(std::format("ID3D11Device::CreateRenderTargetView returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_RENDER_TARGET_VIEW_FAILED));
		return MGE_DX11_CREATE_RENDER_TARGET_VIEW_FAILED;
	}

	// If using a depth buffer, recreate it and the DSV

	if (device->renderProps.useDepthBuffer)
	{
		// Create the depth stencil buffer
		D3D11_TEXTURE2D_DESC depthDesc = {};

		depthDesc.Width = newSize.x;
		depthDesc.Height = newSize.y;
		depthDesc.MipLevels = 1;
		depthDesc.ArraySize = 1;
		depthDesc.Format = ConvertMGEFormatToDXGIFormat(device->renderProps.depthBufferFormat);
		depthDesc.SampleDesc.Count = 1;
		depthDesc.Usage = D3D11_USAGE_DEFAULT;
		depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

		hr = d3d11Device->CreateTexture2D(&depthDesc, nullptr, &d3d11DepthBuffer);
		if (FAILED(hr))
		{
			LogString(std::format("ID3D11Device::CreateTexture2D returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_TEXTURE_2D_FAILED));
			return MGE_DX11_CREATE_TEXTURE_2D_FAILED;
		}

		// Create a depth-stencil view

		hr = d3d11Device->CreateDepthStencilView(d3d11DepthBuffer.Get(), nullptr, &d3d11DepthStencilView);
		if (FAILED(hr))
		{
			LogString(std::format("ID3D11Device::CreateDepthStencilView returned {}, returning with status 0x{:X}", hr, MGE_DX11_CREATE_DEPTH_STENCIL_VIEW_FAILED));
			return MGE_DX11_CREATE_DEPTH_STENCIL_VIEW_FAILED;
		}
	}

	D3D11_VIEWPORT viewport = {};
	viewport.Width = static_cast<float>(newSize.x);
	viewport.Height = static_cast<float>(newSize.y);
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;

	d3d11DeviceContext->RSSetViewports(1, &viewport);

	// Update the surface resolution in the device render properties
	device->renderProps.surfaceResolution = { newSize.x, newSize.y };

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Rendering functions

MGE_STATUS DirectX11Backend::ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32)
{
	glm::vec4 normalizedColor = glm::vec4(clearColorRGBA32) / 255.0f;

	const float clearColor[] = {
		normalizedColor.r,
		normalizedColor.g,
		normalizedColor.b,
		normalizedColor.a
	};

	d3d11DeviceContext->ClearRenderTargetView(d3d11RTV.Get(), clearColor);

	return MGE_SUCCESS;
}

MGE_STATUS DirectX11Backend::ClearDepthBuffer(GraphicsDevice* device)
{
	d3d11DeviceContext->ClearDepthStencilView(d3d11DepthStencilView.Get(), D3D11_CLEAR_DEPTH, device->renderProps.depthBufferClearValue, 0);

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Utility functions

MGE_STATUS DirectX11Backend::FlushD3D11InfoQueue(GraphicsDevice* device)
{
	size_t messageCount = d3d11InfoQueue->GetNumStoredMessages();

	for (size_t i = 0; i < messageCount; i++)
	{
		size_t msgSize = 0;

		d3d11InfoQueue->GetMessageW(i, nullptr, &msgSize);

		std::vector<char> msgData(msgSize);

		D3D11_MESSAGE* message = reinterpret_cast<D3D11_MESSAGE*>(msgData.data());

		if (SUCCEEDED(d3d11InfoQueue->GetMessageW(i, message, &msgSize)))
		{
			LogLevel logLevel = {};
			switch (message->Severity)
			{
			case D3D11_MESSAGE_SEVERITY_ERROR:
			case D3D11_MESSAGE_SEVERITY_CORRUPTION: logLevel = LOG_LEVEL_ERROR; break;
			case D3D11_MESSAGE_SEVERITY_WARNING: logLevel = LOG_LEVEL_WARNING; break;
			case D3D11_MESSAGE_SEVERITY_INFO:
			case D3D11_MESSAGE_SEVERITY_MESSAGE: logLevel = LOG_LEVEL_INFO; break;
			default: return MGE_DX11_INVALID_MESSAGE_SEVERITY;
			};

			if (device->debugOutput == nullptr)
			{
				LogString(message->pDescription, logLevel, LOG_OUTPUT_TYPE_DEFAULT);
				continue;
			}
			else if (device->debugOutput == stdout || device->debugOutput == stderr)
			{
				LogString(message->pDescription, logLevel, LOG_OUTPUT_TYPE_STDIO);
				continue;
			}
			else
			{
				LogString(message->pDescription, logLevel, LOG_OUTPUT_TYPE_FILE, device->debugOutput);
				continue;
			}
			
			continue;

		}
	}

	d3d11InfoQueue->ClearStoredMessages();

	return MGE_SUCCESS;
}

DXGI_FORMAT ConvertMGEFormatToDXGIFormat(MGE::MGE_FORMAT format)
{
	switch (format)
	{
	case MGE_FORMAT_UNKNOWN: return DXGI_FORMAT_UNKNOWN; break;
	case MGE_FORMAT_R8_UNORM: return DXGI_FORMAT_R8_UNORM; break;
	case MGE_FORMAT_R8_SNORM: return DXGI_FORMAT_R8_SNORM; break;
	case MGE_FORMAT_R8_UINT: return DXGI_FORMAT_R8_UINT; break;
	case MGE_FORMAT_R8_SINT: return DXGI_FORMAT_R8_SINT; break;
	case MGE_FORMAT_R8G8_UNORM: return DXGI_FORMAT_R8G8_UNORM; break;
	case MGE_FORMAT_R8G8_SNORM: return DXGI_FORMAT_R8G8_SNORM; break;
	case MGE_FORMAT_R8G8_UINT: return DXGI_FORMAT_R8G8_UINT; break;
	case MGE_FORMAT_R8G8_SINT: return DXGI_FORMAT_R8G8_SINT; break;
	case MGE_FORMAT_R8G8B8A8_UNORM: return DXGI_FORMAT_R8G8B8A8_UNORM; break;
	case MGE_FORMAT_R8G8B8A8_SNORM: return DXGI_FORMAT_R8G8B8A8_SNORM; break;
	case MGE_FORMAT_R8G8B8A8_UINT: return DXGI_FORMAT_R8G8B8A8_UINT; break;
	case MGE_FORMAT_R8G8B8A8_SINT: return DXGI_FORMAT_R8G8B8A8_SINT; break;
	case MGE_FORMAT_R8G8B8A8_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB; break;
	case MGE_FORMAT_B8G8R8A8_UNORM: return DXGI_FORMAT_B8G8R8A8_UNORM; break;
	case MGE_FORMAT_B8G8R8A8_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM_SRGB; break;
	case MGE_FORMAT_R16_UNORM: return DXGI_FORMAT_R16_UNORM; break;
	case MGE_FORMAT_R16_SNORM: return DXGI_FORMAT_R16_SNORM; break;
	case MGE_FORMAT_R16_UINT: return DXGI_FORMAT_R16_UINT; break;
	case MGE_FORMAT_R16_SINT: return DXGI_FORMAT_R16_SINT; break;
	case MGE_FORMAT_R16_FLOAT: return DXGI_FORMAT_R16_FLOAT; break;
	case MGE_FORMAT_R16G16_UNORM: return DXGI_FORMAT_R16G16_UNORM; break;
	case MGE_FORMAT_R16G16_SNORM: return DXGI_FORMAT_R16G16_SNORM; break;
	case MGE_FORMAT_R16G16_UINT: return DXGI_FORMAT_R16G16_UINT; break;
	case MGE_FORMAT_R16G16_SINT: return DXGI_FORMAT_R16G16_SINT; break;
	case MGE_FORMAT_R16G16_FLOAT: return DXGI_FORMAT_R16G16_FLOAT; break;
	case MGE_FORMAT_R16G16B16A16_UNORM: return DXGI_FORMAT_R16G16B16A16_UNORM; break;
	case MGE_FORMAT_R16G16B16A16_SNORM: return DXGI_FORMAT_R16G16B16A16_SNORM; break;
	case MGE_FORMAT_R16G16B16A16_UINT: return DXGI_FORMAT_R16G16B16A16_UINT; break;
	case MGE_FORMAT_R16G16B16A16_SINT: return DXGI_FORMAT_R16G16B16A16_SINT; break;
	case MGE_FORMAT_R16G16B16A16_FLOAT: return DXGI_FORMAT_R16G16B16A16_FLOAT; break;
	case MGE_FORMAT_R32_UINT: return DXGI_FORMAT_R32_UINT; break;
	case MGE_FORMAT_R32_SINT: return DXGI_FORMAT_R32_SINT; break;
	case MGE_FORMAT_R32_FLOAT: return DXGI_FORMAT_R32_FLOAT; break;
	case MGE_FORMAT_R32G32_UINT: return DXGI_FORMAT_R32G32_UINT; break;
	case MGE_FORMAT_R32G32_SINT: return DXGI_FORMAT_R32G32_SINT; break;
	case MGE_FORMAT_R32G32_FLOAT: return DXGI_FORMAT_R32G32_FLOAT; break;
	case MGE_FORMAT_R32G32B32_UINT: return DXGI_FORMAT_R32G32B32_UINT; break;
	case MGE_FORMAT_R32G32B32_SINT: return DXGI_FORMAT_R32G32B32_SINT; break;
	case MGE_FORMAT_R32G32B32_FLOAT: return DXGI_FORMAT_R32G32B32_FLOAT; break;
	case MGE_FORMAT_R32G32B32A32_UINT: return DXGI_FORMAT_R32G32B32A32_UINT; break;
	case MGE_FORMAT_R32G32B32A32_SINT: return DXGI_FORMAT_R32G32B32A32_SINT; break;
	case MGE_FORMAT_R32G32B32A32_FLOAT: return DXGI_FORMAT_R32G32B32A32_FLOAT; break;
	case MGE_FORMAT_D16_UNORM: return DXGI_FORMAT_D16_UNORM; break;
	case MGE_FORMAT_D32_FLOAT: return DXGI_FORMAT_D32_FLOAT; break;
	case MGE_FORMAT_D24_UNORM_S8_UINT: return DXGI_FORMAT_D24_UNORM_S8_UINT; break;
	case MGE_FORMAT_D32_FLOAT_S8_UINT: return DXGI_FORMAT_D32_FLOAT_S8X24_UINT; break;
	default: return DXGI_FORMAT_UNKNOWN;
	};

	return DXGI_FORMAT_UNKNOWN;
}

#pragma endregion