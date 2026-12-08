#include <Private\Backends\VulkanBackend.hpp>

#include <Private\Utility\Logger.hpp>

using namespace MGE;

// Helper macro that returns true if status == VK_SUCCESS, false if status != VK_SUCCESS
#define VK_ERROR(status) ((status) != VK_SUCCESS)

VkFormat ConvertMGEFormatToVkFormat(MGE_FORMAT format);
VkImageAspectFlags GetDepthStencilAspectFlags(VkFormat format);

#pragma region Vulkan Initialization

MGE_STATUS VulkanBackend::InitializeBackend(GraphicsDevice* device)
{
	VkResult status;

	//
	// Create VkInstance
	//

	appInfo = {};
	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName = "MGE Graphics Engine - Vulkan Backend";
	appInfo.applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
	appInfo.pEngineName = "MGE Graphics Engine";
	appInfo.engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);

	switch (device->APIMinorVersion)
	{
	case 0: appInfo.apiVersion = VK_API_VERSION_1_0; break;
	case 1: appInfo.apiVersion = VK_API_VERSION_1_1; break;
	case 2: appInfo.apiVersion = VK_API_VERSION_1_2; break;
	case 3: appInfo.apiVersion = VK_API_VERSION_1_3; break;
	case 4: appInfo.apiVersion = VK_API_VERSION_1_4; break;
	default: return MGE_UNKNOWN_GRAPHICS_API_MINOR_VERSION;
	};

	// Store all of the instance extensions
	std::vector<const char*> instanceExtensions;
	instanceExtensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME); // Mandatory extension, allows us to draw on the window surface
	instanceExtensions.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME); // Allows to create a Win32 surface

	switch (device->APIMinorVersion)
	{
	case 0:
	{
		instanceExtensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME); // For vulkan 1.0 add the extension to be able to query the extended physical device features
		break;
	}
	default: break;
	}

	if (device->debugLayers) instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

	//
	// Ensure that the requested extensions are supported by Vulkan
	//

	{
		// First get the available extensions
		// First vkEnumerateInstanceExtensionProperties call is to get the extension count
		// Second vkEnumerateInstanceExtensionProperties call is to get the actual extension data

		uint32_t extensionCount = 0;

		status = vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr); // Query the extension count
		if (VK_ERROR(status))
		{
			LogString(std::format("vkEnumerateInstanceExtensionProperties returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_INSTANCE_EXTENSION_COUNT_FAILED));
			return MGE_VULKAN_GET_INSTANCE_EXTENSION_COUNT_FAILED;
		}

		std::vector<VkExtensionProperties> availableExtensions(extensionCount);

		status = vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, availableExtensions.data()); // Get the actual extension properties
		if (VK_ERROR(status))
		{
			LogString(std::format("vkEnumerateInstanceExtensionProperties returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_INSTANCE_EXTENSIONS_FAILED));
			return MGE_VULKAN_GET_INSTANCE_EXTENSIONS_FAILED;
		}

		// Iterate over the instanceExtensions, and for each extension, check if it's in the availableExtensions vector

		for (size_t i = 0; i < instanceExtensions.size(); i++)
		{
			const char* ext = instanceExtensions[i];
			bool found = false;

			for (size_t j = 0; j < availableExtensions.size(); j++)
			{
				VkExtensionProperties extProps = availableExtensions[j];

				if (strcmp(extProps.extensionName, ext) == 0)
				{
					found = true;
					break;
				}
			}

			if (!found)
			{
				LogString(std::format("Extension with the name {} isn't supported", ext));
				return MGE_VULKAN_EXTENSION_NOT_SUPPORTED;
			}
		}
	}

	//
	// Ensure all needed instance layers are supported
	//

	std::vector<const char*> instanceLayers;
	if (device->debugLayers) instanceLayers.push_back("VK_LAYER_KHRONOS_validation");

	{
		uint32_t layerCount = 0;

		status = vkEnumerateInstanceLayerProperties(&layerCount, nullptr); // Query the extension count
		if (VK_ERROR(status))
		{
			LogString(std::format("vkEnumerateInstanceLayerProperties returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_INSTANCE_LAYER_COUNT_FAILED));
			return MGE_VULKAN_GET_INSTANCE_LAYER_COUNT_FAILED;
		}

		std::vector<VkLayerProperties> availableLayers(layerCount);

		status = vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data()); // Get the actual extension properties
		if (VK_ERROR(status))
		{
			LogString(std::format("vkEnumerateInstanceLayerProperties returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_INSTANCE_LAYERS_FAILED));
			return MGE_VULKAN_GET_INSTANCE_LAYERS_FAILED;
		}

		// Iterate over the instanceLayers, and for each layer, check if it's in the availableLayers vector

		for (size_t i = 0; i < instanceLayers.size(); i++)
		{
			const char* layer = instanceLayers[i];
			bool found = false;

			for (size_t j = 0; j < availableLayers.size(); j++)
			{
				VkLayerProperties layerProps = availableLayers[j];

				if (strcmp(layerProps.layerName, layer) == 0)
				{
					found = true;
					break;
				}
			}

			if (!found)
			{
				LogString(std::format("Layer with the name {} isn't supported", layer));
				return MGE_VULKAN_LAYER_NOT_SUPPORTED;
			}
		}
	}

	//
	// Now create the VkInstance
	//

	std::vector<const char*> enabledLayers;

	if (device->debugLayers) enabledLayers.push_back("VK_LAYER_KHRONOS_validation");

	VkInstanceCreateInfo instanceDesc = {};
	instanceDesc.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	instanceDesc.pApplicationInfo = &appInfo;
	instanceDesc.enabledExtensionCount = static_cast<uint32_t>(instanceExtensions.size());
	instanceDesc.ppEnabledExtensionNames = instanceExtensions.data();
	instanceDesc.enabledLayerCount = static_cast<uint32_t>(enabledLayers.size());
	instanceDesc.ppEnabledLayerNames = enabledLayers.data();

	status = vkCreateInstance(&instanceDesc, nullptr, &vkInstance);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkCreateInstance returned {}, returning with status 0x{:X}", status, MGE_VULKAN_CREATE_INSTANCE_FAILED));
		return MGE_VULKAN_CREATE_INSTANCE_FAILED;
	}

	//
	// Load instance function pointers for various functions that can be exposed through extensions instead of core functions
	//

	MGE_STATUS mgeStatus = LoadInstanceFunctionPtrs(device);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	//
	// Create the win32 VkSurface
	//

	VkWin32SurfaceCreateInfoKHR surfaceDesc = {};
	surfaceDesc.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
	surfaceDesc.hwnd = device->hWnd;
	surfaceDesc.hinstance = device->hInstance;

	status = vkCreateWin32SurfaceKHR(vkInstance, &surfaceDesc, nullptr, &vkSurface);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkCreateWin32SurfaceKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_CREATE_WIN32_SURFACE_FAILED));
		return MGE_VULKAN_CREATE_WIN32_SURFACE_FAILED;
	}

	//
	// Select a Physical Device(GPU)
	// This is a very long and complicated process, so we put that code into it's own function that we call here
	// Also put all of the requested device extensions into a vector to pass to the function
	//

	std::vector<const char*> requestedPhysicalDeviceExtensions;
	requestedPhysicalDeviceExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME); // We need the swapchain to have the backbuffers to render to

	// We need Dynamic Rendering and Synchronization 2, for Vulkan 1.0-1.2, those are extensions
	if (device->APIMinorVersion < 3)
	{
		requestedPhysicalDeviceExtensions.push_back(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME);
		requestedPhysicalDeviceExtensions.push_back(VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME);
	}

	// Dynamic rendering requires Depth Stencil Resolve, for vulkan 1.0 and 1.1 this is an extension
	// That extension also requires Create Renderpass2 extension
	if (device->APIMinorVersion < 2)
	{
		requestedPhysicalDeviceExtensions.push_back(VK_KHR_DEPTH_STENCIL_RESOLVE_EXTENSION_NAME);
		requestedPhysicalDeviceExtensions.push_back(VK_KHR_CREATE_RENDERPASS_2_EXTENSION_NAME);
	}

	mgeStatus = SelectPhysicalDevice(device, requestedPhysicalDeviceExtensions);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	//
	// We have finally selected the physical device.
	// Next we need to create the virtual device(VkDevice)
	//

	VkDeviceCreateInfo deviceDesc = {};
	deviceDesc.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	deviceDesc.enabledExtensionCount = static_cast<uint32_t>(requestedPhysicalDeviceExtensions.size());
	deviceDesc.ppEnabledExtensionNames = requestedPhysicalDeviceExtensions.data();
	deviceDesc.flags = 0;
	deviceDesc.pEnabledFeatures = nullptr;

	// Add the queue family descriptor

	float queuePriorities[] = {
		1.0f,
	};

	VkDeviceQueueCreateInfo queueDesc = {};
	queueDesc.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	queueDesc.queueFamilyIndex = selectedGPU.selectedQueueFamily;
	queueDesc.queueCount = 1;
	queueDesc.pQueuePriorities = queuePriorities;

	deviceDesc.queueCreateInfoCount = 1;
	deviceDesc.pQueueCreateInfos = &queueDesc;

	// Add the enabled features to pNext(not pEnabledFeatures)

	VkPhysicalDeviceFeatures2 enabledFeatures2 = {};
	enabledFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	
	VkPhysicalDeviceDynamicRenderingFeaturesKHR enabledDynamicRendering = {};
	enabledDynamicRendering.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;

	VkPhysicalDeviceSynchronization2FeaturesKHR enabledSynchronization2 = {};
	enabledSynchronization2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES_KHR;

	VkPhysicalDeviceVulkan13Features enabledFeatures13 = {};
	enabledFeatures13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

	if (device->APIMinorVersion >= 3)
	{
		// For Vulkan 1.3+ enable Dynamic Rendering and Sync2 in the Vulkan13 features
		enabledFeatures13.dynamicRendering = VK_TRUE;
		enabledFeatures13.synchronization2 = VK_TRUE;

		enabledFeatures2.pNext = &enabledFeatures13;
	}
	else
	{
		// For older versions enable it through the extension structs
		enabledDynamicRendering.dynamicRendering = VK_TRUE;
		enabledSynchronization2.synchronization2 = VK_TRUE;

		enabledDynamicRendering.pNext = &enabledSynchronization2;
		enabledFeatures2.pNext = &enabledDynamicRendering;
	}

	deviceDesc.pNext = &enabledFeatures2;

	status = vkCreateDevice(selectedGPU.device, &deviceDesc, nullptr, &vkDevice);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkCreateDevice returned {}, returning with status 0x{:X}", status, MGE_VULKAN_CREATE_DEVICE_FAILED));
		return MGE_VULKAN_CREATE_DEVICE_FAILED;
	}

	//
	// Get the graphics queue
	//

	vkGetDeviceQueue(vkDevice, selectedGPU.selectedQueueFamily, 0, &vkGraphicsQueue);

	//
	// Load device function pointers for various functions that can be exposed through extensions instead of core functions
	//

	mgeStatus = LoadDeviceFunctionPtrs(device);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	//
	// Setup the debug layers
	//

	if (device->debugLayers)
	{
		VkDebugUtilsMessengerCreateInfoEXT debugMessengerDesc = {};

		debugMessengerDesc.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
		debugMessengerDesc.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

		debugMessengerDesc.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

		debugMessengerDesc.pfnUserCallback = VulkanDebugCallback;
		debugMessengerDesc.pUserData = device->debugOutput;

		status = pfnCreateDebugUtilsMessengerEXT(vkInstance, &debugMessengerDesc, nullptr, &vkDebugUtils);
		if (VK_ERROR(status))
		{
			LogString(std::format("Failed to create Vulkan debug utils: {}, returning with status 0x{:X}", status, MGE_VULKAN_CREATE_DEBUG_UTILS_FAILED));
			return MGE_VULKAN_CREATE_DEBUG_UTILS_FAILED;
		}
	}

	//
	// Initialize a helper Vulkan library: VMA - Virtual Memory Allocator
	//

	VmaAllocatorCreateInfo vmaDesc = {};
	vmaDesc.vulkanApiVersion = appInfo.apiVersion;
	vmaDesc.physicalDevice = selectedGPU.device;
	vmaDesc.device = vkDevice;
	vmaDesc.instance = vkInstance;

	status = vmaCreateAllocator(&vmaDesc, &vmaAllocator);
	if (VK_ERROR(status))
	{
		LogString(std::format("vmaCreateAllocator returned {}, returning with status 0x{:X}", status, MGE_VMA_CREATE_ALLOCATOR_FAILED));
		return MGE_VMA_CREATE_ALLOCATOR_FAILED;
	}

	//
	// Create the Command Pool
	//

	VkCommandPoolCreateInfo poolDesc = {};
	poolDesc.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolDesc.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	poolDesc.queueFamilyIndex = selectedGPU.selectedQueueFamily;

	status = vkCreateCommandPool(vkDevice, &poolDesc, nullptr, &vkCommandPool);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkCreateCommandPool returned {}, returning with status 0x{:X}", status, MGE_VULKAN_CREATE_COMMAND_POOL_FAILED));
		return MGE_VULKAN_CREATE_COMMAND_POOL_FAILED;
	}

	frames.resize(device->renderProps.framesInFlight);

	//
	// Initialize each frame resource
	//

	for (size_t i = 0; i < device->renderProps.framesInFlight; i++)
	{
		VulkanFrameResource* frame = &frames[i];

		// Create the command buffer
		VkCommandBufferAllocateInfo bufferDesc = {};
		bufferDesc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		bufferDesc.commandPool = vkCommandPool;
		bufferDesc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		bufferDesc.commandBufferCount = 1;

		status = vkAllocateCommandBuffers(vkDevice, &bufferDesc, &frame->vkCommandBuffer);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkAllocateCommandBuffers for index {} returned {}, returning with status 0x{:X}", i, status, MGE_VULKAN_ALLOCATE_COMMAND_BUFFER_FAILED));
			return MGE_VULKAN_ALLOCATE_COMMAND_BUFFER_FAILED;
		}

		// Create the image available semaphore

		VkSemaphoreCreateInfo semaphoreDesc = {};
		semaphoreDesc.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		status = vkCreateSemaphore(vkDevice, &semaphoreDesc, nullptr, &frame->imageAvailableSemaphore);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkCreateSemaphore for index {} returned {}, returning with status 0x{:X}", i, status, MGE_VULKAN_CREATE_SEMAPHORE_FAILED));
			return MGE_VULKAN_CREATE_SEMAPHORE_FAILED;
		}

		// Create the in-flight fence

		VkFenceCreateInfo fenceDesc = {};
		fenceDesc.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fenceDesc.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		status = vkCreateFence(vkDevice, &fenceDesc, nullptr, &frame->inFlightFence);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkCreateFence for index {} returned {}, returning with status 0x{:X}", i, status, MGE_VULKAN_CREATE_FENCE_FAILED));
			return MGE_VULKAN_CREATE_FENCE_FAILED;
		}
	}

	currentFrameIndex = 0;

	//
	// Create the swapchain
	//

	if (selectedGPU.surfaceCaps.currentExtent.width != UINT32_MAX) surfaceExtent = selectedGPU.surfaceCaps.currentExtent;
	else
	{
		RECT clientRect = {};
		GetClientRect(device->hWnd, &clientRect);

		uint32_t width = static_cast<uint32_t>(clientRect.right - clientRect.left);
		uint32_t height = static_cast<uint32_t>(clientRect.bottom - clientRect.top);

		surfaceExtent.width = std::clamp(width, selectedGPU.surfaceCaps.minImageExtent.width, selectedGPU.surfaceCaps.maxImageExtent.width);
		surfaceExtent.height = std::clamp(height, selectedGPU.surfaceCaps.minImageExtent.height, selectedGPU.surfaceCaps.maxImageExtent.height);
	}

	vkPresentMode = {};
	switch (device->renderProps.presentMode)
	{
	case PRESENT_MODE_FIFO: vkPresentMode = VK_PRESENT_MODE_FIFO_KHR; break;
	case PRESENT_MODE_IMMEDIATE: vkPresentMode = VK_PRESENT_MODE_IMMEDIATE_KHR; break;
	case PRESENT_MODE_MAILBOX: vkPresentMode = VK_PRESENT_MODE_MAILBOX_KHR; break;
	case PRESENT_MODE_FIFO_RELAXED: vkPresentMode = VK_PRESENT_MODE_FIFO_RELAXED_KHR; break;
	default: return MGE_UNSUPPORTED_PRESENT_MODE;
	};

	VkSwapchainCreateInfoKHR swapchainDesc = {};
	swapchainDesc.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	swapchainDesc.surface = vkSurface;
	swapchainDesc.minImageCount = device->renderProps.swapchainBufferCount;
	swapchainDesc.imageFormat = selectedGPU.surfaceFormat.format;
	swapchainDesc.imageColorSpace = selectedGPU.surfaceFormat.colorSpace;
	swapchainDesc.imageExtent = surfaceExtent;
	swapchainDesc.imageArrayLayers = 1;
	swapchainDesc.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	swapchainDesc.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	swapchainDesc.preTransform = selectedGPU.surfaceCaps.currentTransform;
	swapchainDesc.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	swapchainDesc.presentMode = vkPresentMode;
	swapchainDesc.clipped = VK_TRUE;
	swapchainDesc.oldSwapchain = VK_NULL_HANDLE;

	status = vkCreateSwapchainKHR(vkDevice, &swapchainDesc, nullptr, &vkSwapchain);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkCreateSwapchainKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_CREATE_SWAPCHAIN_FAILED));
		return MGE_VULKAN_CREATE_SWAPCHAIN_FAILED;
	}

	//
	// Start the first command buffer to record initialization commands
	//

	VkCommandBufferBeginInfo cmdBeginDesc = {};
	cmdBeginDesc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

	status = vkBeginCommandBuffer(frames[currentFrameIndex].vkCommandBuffer, &cmdBeginDesc);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkBeginCommandBuffer returned {}, returning with status 0x{:X}", status, MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED));
		return MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED;
	}

	//
	// Acquire the swapchain images and create image views
	//

	backBuffers.resize(device->renderProps.swapchainBufferCount);

	// Additionally, make sure that the actual created image count matches the requested
	uint32_t imageCount = 0;
	status = vkGetSwapchainImagesKHR(vkDevice, vkSwapchain, &imageCount, nullptr);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkGetSwapchainImagesKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_SWAPCHAIN_IMAGE_COUNT_FAILED));
		return MGE_VULKAN_GET_SWAPCHAIN_IMAGE_COUNT_FAILED;
	}

	if (imageCount != device->renderProps.swapchainBufferCount) return MGE_VULKAN_NOT_ENOUGH_SWAPCHAIN_IMAGES_CREATED;

	mgeStatus = CreateBackBufferResources(device);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	//
	// If using depth buffers, create a depth image using VMA and a view for it
	//

	if (device->renderProps.useDepthBuffer)
	{
		mgeStatus = CreateDepthBuffers(device);
		if (MGE_ERROR(mgeStatus)) return mgeStatus;
	}

	//
	// Lastly allocate descriptor pools for various resource types
	// Because we're using VMA to handle those allocations, it will pack multiple allocations into 1 slot, allowing us to have a lot more resources, but the specified values should still be pretty large for a graphics engine
	// 

	VkDescriptorPoolSize poolSizes[] = {
		{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1024 }, // 1024 uniform buffer slots
		{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 256 }, // 256 storage buffer slots
		{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4096 }, // 4096 combined image samplers
		{ VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 512 }, // 512 standalone sampled images
		{ VK_DESCRIPTOR_TYPE_SAMPLER, 512 }, // 512 standalone samplers
		{ VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 256 } // 256 storage images
	};

	// Create the descriptor pool

	VkDescriptorPoolCreateInfo descPoolDesc = {};
	descPoolDesc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	descPoolDesc.flags = 0;
	descPoolDesc.maxSets = 4096; // Combined max amount of slots. For now use 4096 as a high limit
	descPoolDesc.poolSizeCount = static_cast<uint32_t>(sizeof(poolSizes) / sizeof(poolSizes[0]));
	descPoolDesc.pPoolSizes = poolSizes;

	status = vkCreateDescriptorPool(vkDevice, &descPoolDesc, nullptr, &vkDescPool);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkCreateImageView returned {}, returning with status 0x{:X}", status, MGE_VULKAN_CREATE_DESCRIPTOR_POOL_FAILED));
		return MGE_VULKAN_CREATE_DESCRIPTOR_POOL_FAILED;
	}

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::SelectPhysicalDevice(GraphicsDevice* device, std::vector<const char*> requestedDeviceExtensions)
{
	//
	// Select a physical device(GPU)
	// First from the list of installed devices, discard any unsuitable ones
	// Then assign each physical device a score, and choose the one with the highest score
	//

	// Get the physical device count
	uint32_t physicalDeviceCount = 0;

	VkResult status = vkEnumeratePhysicalDevices(vkInstance, &physicalDeviceCount, nullptr);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkEnumeratePhysicalDevices returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_COUNT_FAILED));
		return MGE_VULKAN_GET_PHYSICAL_DEVICE_COUNT_FAILED;
	}

	if (physicalDeviceCount == 0) return MGE_NO_SUITABLE_GPU_FOUND;

	// Get the physical devices
	std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);

	std::vector<CompatiblePhysicalDeviceDesc> compatibleDevices;
	compatibleDevices.reserve(physicalDeviceCount);

	status = vkEnumeratePhysicalDevices(vkInstance, &physicalDeviceCount, physicalDevices.data());
	if (VK_ERROR(status))
	{
		LogString(std::format("vkEnumeratePhysicalDevices returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICES_FAILED));
		return MGE_VULKAN_GET_PHYSICAL_DEVICES_FAILED;
	}

	// Helper lambda to check whether the device supports the requested extensions
	auto deviceSupportsExtensions = [&](VkPhysicalDevice device, const std::vector<const char*>& extensionsRequired) -> MGE_STATUS
		{
			uint32_t extensionCount = 0;

			status = vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
			if (VK_ERROR(status))
			{
				LogString(std::format("vkEnumerateDeviceExtensionProperties returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSION_COUNT_FAILED));
				return MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSION_COUNT_FAILED;
			}

			std::vector<VkExtensionProperties> extensions(extensionCount);

			status = vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, extensions.data());
			if (VK_ERROR(status))
			{
				LogString(std::format("vkEnumerateDeviceExtensionProperties returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSIONS_FAILED));
				return MGE_VULKAN_GET_PHYSICAL_DEVICE_EXTENSIONS_FAILED;
			}

			for (size_t i = 0; i < extensionsRequired.size(); i++)
			{
				const char* extension = extensionsRequired[i];
				bool found = false;
				for (size_t j = 0; j < extensions.size(); j++)
				{
					const VkExtensionProperties& properties = extensions[j];

					if (strcmp(properties.extensionName, extension) == 0)
					{
						found = true;
						break;
					}
				}
				if (!found) return MGE_UNSUPPORTED;
			}

			return MGE_SUCCESS;
		};

	// Iterate over each physical device and make sure it's compatible
	for (size_t i = 0; i < physicalDeviceCount; i++)
	{
		VkPhysicalDevice pDevice = physicalDevices[i];

		// Query the device properties
		VkPhysicalDeviceProperties devProps = {};
		vkGetPhysicalDeviceProperties(pDevice, &devProps);

		// Check if the device supports the requested Vulkan version
		if (devProps.apiVersion < appInfo.apiVersion) continue;

		// Get the vulkan features
		// Have structures for every vulkan API version, but only link up until the latest supported feature structure based off the API Version
		// Also have some structures for some extensions

		VkPhysicalDeviceVulkan14Features features14 = {};
		features14.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES;

		VkPhysicalDeviceVulkan13Features features13 = {};
		features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
		if (device->APIMinorVersion > 3) features13.pNext = &features14;

		VkPhysicalDeviceVulkan12Features features12 = {};
		features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
		if (device->APIMinorVersion > 2) features12.pNext = &features13;

		VkPhysicalDeviceVulkan11Features features11 = {};
		features11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
		if (device->APIMinorVersion > 1) features11.pNext = &features12;

		VkPhysicalDeviceFeatures2 features2 = {};
		features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
		if (device->APIMinorVersion > 0) features2.pNext = &features11;

		if (device->APIMinorVersion > 0) vkGetPhysicalDeviceFeatures2(pDevice, &features2);
		else pfnGetPhysicalDeviceFeatures2KHR(pDevice, &features2);

		// Next we need to make sure Dynamic Rendering and Synchronization2 are supported.
		// For Vulkan 1.3+ we can simply check the features13
		// For the older versions, we need to check the support by checking the device extensions
		// Those extension names, if needed, are already inside the requestedDeviceExtensions vector
		// However we still need to query some extra structs using vkGetPhysicalDeviceFeatures2 to ensure they're enabled

		// But first lets ensure all physical device extensions are supported
		MGE_STATUS mgeStatus = deviceSupportsExtensions(pDevice, requestedDeviceExtensions);
		if (mgeStatus == MGE_UNSUPPORTED) continue; // Requested extensions aren't supported

		if (MGE_ERROR(mgeStatus))
		{
			LogString(std::format("Failed to check the physical device extension support for physical device index {}", i));
			return mgeStatus;
		}

		// Only required for Vulkan 1.0-1.2
		VkPhysicalDeviceDynamicRenderingFeaturesKHR compat_dynamicRendering = {};
		compat_dynamicRendering.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;

		VkPhysicalDeviceSynchronization2FeaturesKHR compat_synchronization2 = {};
		compat_synchronization2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES_KHR;

		if (device->APIMinorVersion > 2 && (!features13.dynamicRendering || !features13.synchronization2)) continue;
		else
		{
			compat_dynamicRendering.pNext = &compat_synchronization2;

			VkPhysicalDeviceFeatures2 placeholderFeatures2 = {};
			placeholderFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
			placeholderFeatures2.pNext = &compat_dynamicRendering;

			if (device->APIMinorVersion > 0) vkGetPhysicalDeviceFeatures2(pDevice, &placeholderFeatures2);
			else pfnGetPhysicalDeviceFeatures2KHR(pDevice, &placeholderFeatures2);

			if (!compat_dynamicRendering.dynamicRendering || !compat_synchronization2.synchronization2) continue;
		}

		// Ensure that the selected Swapchain and depth buffer(if using) formats are supported

		// Get the supported surface format count
		uint32_t surfaceFormatCount = 0;

		status = vkGetPhysicalDeviceSurfaceFormatsKHR(pDevice, vkSurface, &surfaceFormatCount, nullptr);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkGetPhysicalDeviceSurfaceFormatsKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMAT_COUNT_FAILED));
			return MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMAT_COUNT_FAILED;
		}

		// Get the supported surface formats
		std::vector<VkSurfaceFormatKHR> surfaceFormats(surfaceFormatCount);

		status = vkGetPhysicalDeviceSurfaceFormatsKHR(pDevice, vkSurface, &surfaceFormatCount, surfaceFormats.data());
		if (VK_ERROR(status))
		{
			LogString(std::format("vkGetPhysicalDeviceSurfaceFormatsKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMATS_FAILED));
			return MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_FORMATS_FAILED;
		}

		// Check if the surface format count is 1 and the first format is of type UNDEFINED
		// That means that the physical device doesn't have a format preference and lets us choose whatever format we want
		// This is legacy Vulkan behavior, in modern Vulkan implementations this is prohibited, but some drivers might still implement this

		VkSurfaceFormatKHR surfaceFormat;

		if (surfaceFormatCount == 1 && surfaceFormats[0].format == VK_FORMAT_UNDEFINED)
		{
			surfaceFormat.format = ConvertMGEFormatToVkFormat(device->renderProps.surfaceFormat);
			surfaceFormat.colorSpace = surfaceFormats[0].colorSpace;
		}
		else
		{
			auto it = std::find_if(surfaceFormats.begin(), surfaceFormats.end(), [device](const VkSurfaceFormatKHR& format) {
				return format.format == ConvertMGEFormatToVkFormat(device->renderProps.surfaceFormat) && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
				});

			if (it == surfaceFormats.end()) continue; // The requested surface format isn't supported, physical device isn't suitable

			surfaceFormat = *it;
		}

		// Get the physical device format properties for the swapchain format
		// This is to ensure the physical device supports 

		VkFormatProperties swapchainFormatProps = {};
		vkGetPhysicalDeviceFormatProperties(pDevice, ConvertMGEFormatToVkFormat(device->renderProps.surfaceFormat), &swapchainFormatProps);

		VkFormatFeatureFlags requiredSwapchainFormatFeatures = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT;
		if ((swapchainFormatProps.optimalTilingFeatures & requiredSwapchainFormatFeatures) != requiredSwapchainFormatFeatures) continue; // Physical device doesn't support the needed swapchain format features

		// Get the physical device format properties for the depth buffer format, if using a depth buffer

		if (device->renderProps.useDepthBuffer)
		{
			VkFormatProperties depthFormatProps = {};
			vkGetPhysicalDeviceFormatProperties(pDevice, ConvertMGEFormatToVkFormat(device->renderProps.depthBufferFormat), &depthFormatProps);

			VkFormatFeatureFlags requiredDepthFormatFeatures = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT;
			if ((depthFormatProps.optimalTilingFeatures & requiredDepthFormatFeatures) != requiredDepthFormatFeatures) continue; // Physical device doesn't support the needed depth buffer format features
		}

		// Check the Physical Device surface capabilities

		VkSurfaceCapabilitiesKHR surfaceCaps = {};

		status = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pDevice, vkSurface, &surfaceCaps);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkGetPhysicalDeviceSurfaceCapabilitiesKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_CAPABILITIES_FAILED));
			return MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_CAPABILITIES_FAILED;
		}

		VkImageUsageFlags requiredUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		if ((surfaceCaps.supportedUsageFlags & requiredUsage) != requiredUsage) continue; // Physical device doesn't support the required usage flags

		// Make sure the requested backbuffer count is supported by the physical device. maxImageCount being 0 means there is no limit
		if (surfaceCaps.minImageCount > device->renderProps.swapchainBufferCount) continue; // The minimum swapchain image count is above the requested
		if (surfaceCaps.maxImageCount != 0 && surfaceCaps.maxImageCount < device->renderProps.swapchainBufferCount) continue; // The maximum swapchain image count is below the requested

		// Check if the selected present mode is supported by the physical device
		// Vulkan is the only API that supports MAILBOX and VSYNC_RELAXED present modes

		// Get the present mode count
		uint32_t presentModeCount = 0;

		status = vkGetPhysicalDeviceSurfacePresentModesKHR(pDevice, vkSurface, &presentModeCount, nullptr);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkGetPhysicalDeviceSurfacePresentModesKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODE_COUNT_FAILED));
			return MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODE_COUNT_FAILED;
		}

		// Get the present modes
		std::vector<VkPresentModeKHR> presentModes(presentModeCount);

		status = vkGetPhysicalDeviceSurfacePresentModesKHR(pDevice, vkSurface, &presentModeCount, presentModes.data());
		if (VK_ERROR(status))
		{
			LogString(std::format("vkGetPhysicalDeviceSurfacePresentModesKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODES_FAILED));
			return MGE_VULKAN_GET_PHYSICAL_DEVICE_PRESENT_MODES_FAILED;
		}

		// Present mode FIFO is mandatory to be supported by the physical device

		if (vkPresentMode != VK_PRESENT_MODE_FIFO_KHR)
		{
			// Make sure the requested format is supported
			bool supported = false;

			for (size_t j = 0; j < presentModes.size(); j++)
			{
				if (vkPresentMode == presentModes[j])
				{
					supported = true;
					break;
				}
			}

			if (!supported) continue;
		}

		// if using a depth buffer, ensure that the physical device image configuration is supported

		if (device->renderProps.useDepthBuffer)
		{
			VkImageFormatProperties imageProps = {};

			status = vkGetPhysicalDeviceImageFormatProperties(pDevice, ConvertMGEFormatToVkFormat(device->renderProps.depthBufferFormat), VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, 0, &imageProps);
			if (VK_ERROR(status)) continue; // Image config isn't supported
		}

		// Get the physical device queue family properties

		uint32_t queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(pDevice, &queueFamilyCount, nullptr);

		if (queueFamilyCount == 0) continue; // No queue families

		std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(pDevice, &queueFamilyCount, queueFamilies.data());

		uint32_t selectedQueueFamily = UINT32_MAX;

		for (uint32_t j = 0; j < queueFamilyCount; j++)
		{
			const VkQueueFamilyProperties* queueFamily = &queueFamilies[j];

			if (queueFamily->queueCount == 0 || !(queueFamily->queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue; // If there are 0 queues in the queue family or the graphics bit isn't set, go to the next queue

			VkBool32 supportsPresent = VK_FALSE;
			status = vkGetPhysicalDeviceSurfaceSupportKHR(pDevice, j, vkSurface, &supportsPresent);

			if (VK_ERROR(status)) return MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_SUPPORT_FAILED;

			if (!supportsPresent) continue; // Require graphics and present support on the same queue

			selectedQueueFamily = j;
			break;
		}

		if (selectedQueueFamily == UINT32_MAX) continue; // Device doesn't support the required queue family

		// Physical device compatibility checks are complete, add the device to the compatible devices vector

		CompatiblePhysicalDeviceDesc compDesc = {};
		compDesc.device = pDevice;
		compDesc.devProps = devProps;
		compDesc.surfaceCaps = surfaceCaps;
		compDesc.surfaceFormat = surfaceFormat;
		compDesc.queueFamilies = queueFamilies;
		compDesc.selectedQueueFamily = selectedQueueFamily;
		compDesc.score = 0;

		compatibleDevices.push_back(compDesc);
	}

	if (compatibleDevices.empty()) return MGE_NO_SUITABLE_GPU_FOUND;

	//
	// Score all of the compatible devices
	// Unless there is 1 compatible device, then skip scoring
	//

	if (compatibleDevices.size() > 1)
	{
		for (size_t i = 0; i < compatibleDevices.size(); i++)
		{
			CompatiblePhysicalDeviceDesc* desc = &compatibleDevices[i];
			desc->score = 0;

			// Calculate the physical device score

			// First: device type
			switch (desc->devProps.deviceType)
			{
			case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: desc->score += 2000; break;
			case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: desc->score += 700; break;
			case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: desc->score += 500; break;
			case VK_PHYSICAL_DEVICE_TYPE_OTHER: desc->score += 300; break;
			case VK_PHYSICAL_DEVICE_TYPE_CPU: desc->score += 100; break;
			};

			// Second: device local memory

			VkPhysicalDeviceMemoryProperties memoryProps = {};
			vkGetPhysicalDeviceMemoryProperties(desc->device, &memoryProps);

			if (desc->devProps.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU || desc->devProps.deviceType == VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU)
			{
				uint64_t deviceLocalMemory = 0;

				for (uint32_t i = 0; i < memoryProps.memoryHeapCount; i++)
				{
					if (memoryProps.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) deviceLocalMemory += memoryProps.memoryHeaps[i].size;
				}

				desc->score += static_cast<int32_t>(std::min(deviceLocalMemory / (256ULL * 1024 * 1024), 128ULL));
			}

			// Third: Vulkan API Version
			uint32_t deviceAPIVersion = desc->devProps.apiVersion;

			desc->score += static_cast<int32_t>(std::min(VK_API_VERSION_MINOR(deviceAPIVersion) * 10, 40U));

			// TODO: In the future add more scorings, maybe balance the scores given based off the device type
		}

		// Select the device with the highest score

		size_t highestScore = 0;
		size_t bestIndex = 0;
		for (size_t i = 0; i < compatibleDevices.size(); i++)
		{
			CompatiblePhysicalDeviceDesc* desc = &compatibleDevices[i];

			if (desc->score > highestScore)
			{
				highestScore = desc->score;
				bestIndex = i;
			}
		}

		selectedGPU = compatibleDevices[bestIndex];
	}
	else selectedGPU = compatibleDevices[0];

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::CreateBackBufferResources(GraphicsDevice* device)
{
	// Have a temporary vector of swapchain images, later we'll move it to the backBuffers vector
	std::vector<VkImage> swapchainImages(device->renderProps.swapchainBufferCount);

	VkResult status = vkGetSwapchainImagesKHR(vkDevice, vkSwapchain, &device->renderProps.swapchainBufferCount, swapchainImages.data());
	if (VK_ERROR(status))
	{
		LogString(std::format("vkGetSwapchainImagesKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_SWAPCHAIN_IMAGES_FAILED));
		return MGE_VULKAN_GET_SWAPCHAIN_IMAGES_FAILED;
	}

	for (size_t i = 0; i < device->renderProps.swapchainBufferCount; i++)
	{
		VulkanBackBufferResource* backBuffer = &backBuffers[i];

		backBuffer->backBufferImage = swapchainImages[i];

		// Create the swapchain image view
		VkImageViewCreateInfo iViewDesc = {};
		iViewDesc.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		iViewDesc.image = backBuffer->backBufferImage;
		iViewDesc.viewType = VK_IMAGE_VIEW_TYPE_2D;
		iViewDesc.format = selectedGPU.surfaceFormat.format;
		iViewDesc.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		iViewDesc.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		iViewDesc.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		iViewDesc.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

		iViewDesc.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		iViewDesc.subresourceRange.baseMipLevel = 0;
		iViewDesc.subresourceRange.levelCount = 1;
		iViewDesc.subresourceRange.baseArrayLayer = 0;
		iViewDesc.subresourceRange.layerCount = 1;

		status = vkCreateImageView(vkDevice, &iViewDesc, nullptr, &backBuffer->backBufferView);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkCreateImageView for index {} returned {}, returning with status 0x{:X}", i, status, MGE_VULKAN_CREATE_IMAGE_VIEW_FAILED));
			return MGE_VULKAN_CREATE_IMAGE_VIEW_FAILED;
		}

		// Store the initial back buffer layout so the first BeginFrame call would transition it from UNDEFINED to the expected layout
		backBuffer->backBufferLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		// Create the render finished semaphore
		VkSemaphoreCreateInfo semaphoreDesc = {};
		semaphoreDesc.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		status = vkCreateSemaphore(vkDevice, &semaphoreDesc, nullptr, &backBuffer->renderFinishedSemaphore);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkCreateSemaphore for index {} returned {}, returning with status 0x{:X}", i, status, MGE_VULKAN_CREATE_SEMAPHORE_FAILED));
			return MGE_VULKAN_CREATE_SEMAPHORE_FAILED;
		}
	}

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::CreateDepthBuffers(GraphicsDevice* device)
{
	VkFormat depthBufferFormat = ConvertMGEFormatToVkFormat(device->renderProps.depthBufferFormat);
	// Create a depth image and view for each back buffer resource
	for (size_t i = 0; i < device->renderProps.swapchainBufferCount; i++)
	{
		VulkanBackBufferResource* backBuffer = &backBuffers[i];

		// Create the image using VMA
		VmaAllocationCreateInfo allocDesc = {};
		allocDesc.usage = VMA_MEMORY_USAGE_AUTO;
		allocDesc.priority = 1.0f;

		VkImageCreateInfo dsImageDesc = {};
		dsImageDesc.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		dsImageDesc.imageType = VK_IMAGE_TYPE_2D;
		dsImageDesc.format = depthBufferFormat;
		dsImageDesc.extent = { surfaceExtent.width, surfaceExtent.height, 1 };
		dsImageDesc.mipLevels = 1;
		dsImageDesc.arrayLayers = 1;
		dsImageDesc.samples = VK_SAMPLE_COUNT_1_BIT;
		dsImageDesc.tiling = VK_IMAGE_TILING_OPTIMAL;
		dsImageDesc.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		dsImageDesc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		dsImageDesc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		VkResult status = vmaCreateImage(vmaAllocator, &dsImageDesc, &allocDesc, &backBuffer->depthImage, &backBuffer->depthImageAlloc, nullptr);
		if (VK_ERROR(status))
		{
			LogString(std::format("vmaCreateImage for index {} returned {}, returning with status 0x{:X}", i, status, MGE_VMA_CREATE_IMAGE_FAILED));
			return MGE_VMA_CREATE_IMAGE_FAILED;
		}

		// Create the image view
		VkImageViewCreateInfo iViewDesc = {};
		iViewDesc.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		iViewDesc.image = backBuffer->depthImage;
		iViewDesc.viewType = VK_IMAGE_VIEW_TYPE_2D;
		iViewDesc.format = depthBufferFormat;
		iViewDesc.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		iViewDesc.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		iViewDesc.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		iViewDesc.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

		iViewDesc.subresourceRange.aspectMask = GetDepthStencilAspectFlags(depthBufferFormat);
		iViewDesc.subresourceRange.baseMipLevel = 0;
		iViewDesc.subresourceRange.levelCount = 1;
		iViewDesc.subresourceRange.baseArrayLayer = 0;
		iViewDesc.subresourceRange.layerCount = 1;

		status = vkCreateImageView(vkDevice, &iViewDesc, nullptr, &backBuffer->depthImageView);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkCreateImageView for index {} returned {}, returning with status 0x{:X}", i, status, MGE_VULKAN_CREATE_IMAGE_VIEW_FAILED));
			return MGE_VULKAN_CREATE_IMAGE_VIEW_FAILED;
		}

		// Transition the depth buffer from LAYOUT_UNDEFINED to LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL and also some stage and access masks
		VkImageMemoryBarrier2 barrier = {};
		barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
		barrier.srcAccessMask = 0;
		barrier.dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
		barrier.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		barrier.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.image = backBuffer->depthImage;

		barrier.subresourceRange.aspectMask = GetDepthStencilAspectFlags(depthBufferFormat);
		barrier.subresourceRange.baseMipLevel = 0;
		barrier.subresourceRange.levelCount = 1;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount = 1;

		VkDependencyInfo dependencyDesc = {};
		dependencyDesc.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		dependencyDesc.imageMemoryBarrierCount = 1;
		dependencyDesc.pImageMemoryBarriers = &barrier;

		if (device->APIMinorVersion > 2) vkCmdPipelineBarrier2(frames[currentFrameIndex].vkCommandBuffer, &dependencyDesc);
		else pfnCmdPipelineBarrier2KHR(frames[currentFrameIndex].vkCommandBuffer, &dependencyDesc);
	}

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::ReleaseBackend(GraphicsDevice* device)
{
	// Ensure that the GPU has finished all of it's work
	MGE_STATUS status = WaitForDeviceIdle(device);
	if (MGE_ERROR(status)) return status;

	// Destroy the debug utils
	if (vkDebugUtils)
	{
		pfnDestroyDebugUtilsMessengerEXT(vkInstance, vkDebugUtils, nullptr);
		vkDebugUtils = VK_NULL_HANDLE;
	}

	// Destroy the descriptor pool
	if (vkDescPool)
	{
		vkDestroyDescriptorPool(vkDevice, vkDescPool, nullptr);
		vkDescPool = VK_NULL_HANDLE;
	}
	
	// Destroy the back buffer depth images, swapchain and depth image views
	if (!backBuffers.empty())
	{
		for (size_t i = 0; i < device->renderProps.swapchainBufferCount; i++)
		{
			VulkanBackBufferResource* backBuffer = &backBuffers[i];

			// Depth image view
			if (backBuffer->depthImageView)
			{
				vkDestroyImageView(vkDevice, backBuffer->depthImageView, nullptr);
				backBuffer->depthImageView = VK_NULL_HANDLE;
			}

			// Depth image and depth image allocation
			if (backBuffer->depthImage)
			{
				vmaDestroyImage(vmaAllocator, backBuffer->depthImage, backBuffer->depthImageAlloc);
				backBuffer->depthImage = VK_NULL_HANDLE;
				backBuffer->depthImageAlloc = VK_NULL_HANDLE;
			}

			// Swapchain image view
			if (backBuffer->backBufferView)
			{
				vkDestroyImageView(vkDevice, backBuffer->backBufferView, nullptr);
				backBuffer->backBufferView = VK_NULL_HANDLE;
			}

			// Render finished semaphore
			if (backBuffer->renderFinishedSemaphore)
			{
				vkDestroySemaphore(vkDevice, backBuffer->renderFinishedSemaphore, nullptr);
				backBuffer->renderFinishedSemaphore = VK_NULL_HANDLE;
			}

			backBuffer->backBufferImage = VK_NULL_HANDLE; // Backbuffers destroyed together with the swapchain, not separately
		}

		backBuffers.clear();
	}

	// Destroy the swapchain
	if (vkSwapchain)
	{
		vkDestroySwapchainKHR(vkDevice, vkSwapchain, nullptr);
		vkSwapchain = VK_NULL_HANDLE;
	}

	// Destroy the frame resources
	for (size_t i = 0; i < device->renderProps.framesInFlight; i++)
	{
		VulkanFrameResource* frame = &frames[i];

		// In-Flight fence
		if (frame->inFlightFence)
		{
			vkDestroyFence(vkDevice, frame->inFlightFence, nullptr);
			frame->inFlightFence = VK_NULL_HANDLE;
		}

		// Image-Available semaphore
		if (frame->imageAvailableSemaphore)
		{
			vkDestroySemaphore(vkDevice, frame->imageAvailableSemaphore, nullptr);
			frame->imageAvailableSemaphore = VK_NULL_HANDLE;
		}

		*frame = {}; // Clear out the resource
	}

	// Destroy the command pool(this destroys any associated command buffers automatically)
	if (vkCommandPool)
	{
		vkDestroyCommandPool(vkDevice, vkCommandPool, nullptr);
		vkCommandPool = VK_NULL_HANDLE;
	}

	// Destroy the VMA Allocator
	if (vmaAllocator)
	{
		vmaDestroyAllocator(vmaAllocator);
		vmaAllocator = VK_NULL_HANDLE;
	}

	// Destroy the virtual device
	if (vkDevice)
	{
		vkDestroyDevice(vkDevice, nullptr);
		vkDevice = VK_NULL_HANDLE;
	}

	// Destroy the surface
	if (vkSurface)
	{
		vkDestroySurfaceKHR(vkInstance, vkSurface, nullptr);
		vkSurface = VK_NULL_HANDLE;
	}

	// Destroy the instance
	if (vkInstance)
	{
		vkDestroyInstance(vkInstance, nullptr);
		vkInstance = VK_NULL_HANDLE;
	}

	// Additional cleanup
	selectedGPU = {};
	surfaceExtent = {};

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Display and Command management

MGE_STATUS VulkanBackend::BeginCommandBuffer(GraphicsDevice* device)
{
	// Get the frame resource
	VulkanFrameResource* frame = &frames[currentFrameIndex];

	// Wait for the current command buffer to free up if not free already
	VkResult status = vkWaitForFences(vkDevice, 1, &frame->inFlightFence, VK_TRUE, UINT64_MAX);
	if (status == VK_ERROR_DEVICE_LOST) return MGE_DEVICE_REMOVED;

	if (VK_ERROR(status))
	{
		LogString(std::format("vkWaitForFences returned {}, returning with status 0x{:X}", status, MGE_VULKAN_WAIT_FOR_FENCES_FAILED));
		return MGE_VULKAN_WAIT_FOR_FENCES_FAILED;
	}

	// Reset the same command buffer
	status = vkResetCommandBuffer(frame->vkCommandBuffer, 0);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkResetCommandBuffer returned {}, returning with status 0x{:X}", status, MGE_VULKAN_RESET_COMMAND_BUFFER_FAILED));
		return MGE_VULKAN_RESET_COMMAND_BUFFER_FAILED;
	}

	// Get the next swapchain image index
	status = vkAcquireNextImageKHR(vkDevice, vkSwapchain, UINT64_MAX, frame->imageAvailableSemaphore, VK_NULL_HANDLE, &currentBackBufferIndex);
	if (status == VK_SUBOPTIMAL_KHR)
	{
		if (!IsIconic(device->hWnd)) LogString("vkAcquireNextImageKHR returned VK_SUBOPTIMAL_KHR", LOG_LEVEL_WARNING);
	}
	else if (VK_ERROR(status))
	{
		LogString(std::format("vkAcquireNextImageKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_NEXT_SWAPCHAIN_IMAGE_INDEX_FAILED));
		return MGE_VULKAN_GET_NEXT_SWAPCHAIN_IMAGE_INDEX_FAILED;
	}

	// Begin the command buffer
	VkCommandBufferBeginInfo beginDesc = {};
	beginDesc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

	status = vkBeginCommandBuffer(frame->vkCommandBuffer, &beginDesc);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkBeginCommandBuffer returned {}, returning with status 0x{:X}", status, MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED));
		return MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED;
	}

	VulkanBackBufferResource* backBuffer = &backBuffers[currentBackBufferIndex];

	// Ensure the back buffer is in the expected layout
	if (backBuffer->backBufferLayout != VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
	{
		VkImageMemoryBarrier2 barrier = {};
		barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
		barrier.srcAccessMask = 0;
		barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
		barrier.oldLayout = backBuffer->backBufferLayout;
		barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.image = backBuffer->backBufferImage;

		barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		barrier.subresourceRange.baseMipLevel = 0;
		barrier.subresourceRange.levelCount = 1;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount = 1;

		VkDependencyInfo dependencyDesc = {};
		dependencyDesc.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		dependencyDesc.imageMemoryBarrierCount = 1;
		dependencyDesc.pImageMemoryBarriers = &barrier;

		if (device->APIMinorVersion > 2) vkCmdPipelineBarrier2(frame->vkCommandBuffer, &dependencyDesc);
		else pfnCmdPipelineBarrier2KHR(frame->vkCommandBuffer, &dependencyDesc);

		backBuffer->backBufferLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	}

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::BeginFrame(GraphicsDevice* device)
{
	// Get the frame and backbuffers resources
	VulkanFrameResource* frame = &frames[currentFrameIndex];
	VulkanBackBufferResource* backBuffer = &backBuffers[currentBackBufferIndex];

	// Add the color and depth(if using) attachment(s)
	VkRenderingInfo renderDesc = {};

	VkRenderingAttachmentInfo colorDesc = {};
	colorDesc.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	colorDesc.imageView = backBuffer->backBufferView;
	colorDesc.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	colorDesc.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorDesc.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

	VkRenderingAttachmentInfo depthDesc = {};
	if (device->renderProps.useDepthBuffer)
	{
		depthDesc.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
		depthDesc.imageView = backBuffer->depthImageView;
		depthDesc.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		depthDesc.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		depthDesc.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		depthDesc.clearValue.depthStencil.depth = device->renderProps.depthBufferClearValue;
		depthDesc.clearValue.depthStencil.stencil = 0;

		renderDesc.pDepthAttachment = &depthDesc;
	}
	else renderDesc.pDepthAttachment = nullptr;

	renderDesc.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderDesc.renderArea.offset = { 0, 0 };
	renderDesc.renderArea.extent = surfaceExtent;
	renderDesc.layerCount = 1;
	renderDesc.colorAttachmentCount = 1;
	renderDesc.pColorAttachments = &colorDesc;

	if (device->APIMinorVersion > 2) vkCmdBeginRendering(frame->vkCommandBuffer, &renderDesc);
	else pfnCmdBeginRenderingKHR(frame->vkCommandBuffer, &renderDesc);

	// Setup the viewport and scissor rect
	// Invert some of the viewport values to achieve +Y = up and +X = right

	VkViewport viewport = {};
	viewport.x = 0.0f;
	viewport.y = static_cast<float>(surfaceExtent.height);
	viewport.width = static_cast<float>(surfaceExtent.width);
	viewport.height = -static_cast<float>(surfaceExtent.height);
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;

	vkCmdSetViewport(frame->vkCommandBuffer, 0, 1, &viewport);

	VkRect2D scissorRect = {};
	scissorRect.offset = { 0, 0 };
	scissorRect.extent = surfaceExtent;

	vkCmdSetScissor(frame->vkCommandBuffer, 0, 1, &scissorRect);

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::Present(GraphicsDevice* device)
{
	// Get the frame and backBuffer resources
	VulkanFrameResource* frame = &frames[currentFrameIndex];
	VulkanBackBufferResource* backBuffer = &backBuffers[currentBackBufferIndex];

	// Make sure to end the rendering config
	if (device->APIMinorVersion > 2) vkCmdEndRendering(frame->vkCommandBuffer);
	else pfnCmdEndRenderingKHR(frame->vkCommandBuffer);

	// Check if the backbuffer is in the expected layout, if not, update it
	if (backBuffer->backBufferLayout != VK_IMAGE_LAYOUT_PRESENT_SRC_KHR)
	{
		VkImageMemoryBarrier2 barrier = {};
		barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		barrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
		barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
		barrier.dstAccessMask = 0;
		barrier.oldLayout = backBuffer->backBufferLayout;
		barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.image = backBuffer->backBufferImage;

		barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		barrier.subresourceRange.baseMipLevel = 0;
		barrier.subresourceRange.levelCount = 1;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount = 1;

		VkDependencyInfo dependencyDesc = {};
		dependencyDesc.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		dependencyDesc.imageMemoryBarrierCount = 1;
		dependencyDesc.pImageMemoryBarriers = &barrier;

		if (device->APIMinorVersion > 2) vkCmdPipelineBarrier2(frame->vkCommandBuffer, &dependencyDesc);
		else pfnCmdPipelineBarrier2KHR(frame->vkCommandBuffer, &dependencyDesc);

		backBuffer->backBufferLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
	}

	MGE_STATUS MGEStatus = ExecuteCommandList(device);
	if (MGE_ERROR(MGEStatus)) return MGEStatus;

	VkPresentInfoKHR presentDesc = {};
	presentDesc.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentDesc.waitSemaphoreCount = 1;
	presentDesc.pWaitSemaphores = &backBuffer->renderFinishedSemaphore;
	presentDesc.swapchainCount = 1;
	presentDesc.pSwapchains = &vkSwapchain;
	presentDesc.pImageIndices = &currentBackBufferIndex;

	VkResult status = vkQueuePresentKHR(vkGraphicsQueue, &presentDesc);

	if (status == VK_ERROR_OUT_OF_DATE_KHR) return MGE_VULKAN_SWAPCHAIN_OUT_OF_DATE;
	if (status == VK_SUBOPTIMAL_KHR)
	{
		// Make sure the window isn't minimized, as when it's minimized, Vulkan will contiguously return suboptimal_khr
		if (!IsIconic(device->hWnd)) LogString("vkQueuePresentKHR returned VK_SUBOPTIMAL_KHR", LOG_LEVEL_WARNING);
		return MGE_SUCCESS;
	}

	if (VK_ERROR(status))
	{
		LogString(std::format("vkQueuePresentKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_PRESENT_FAILED));
		return MGE_VULKAN_PRESENT_FAILED;
	}

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::ExecuteInitCommands(GraphicsDevice* device)
{
	// Get the frame resource
	VulkanFrameResource* frame = &frames[currentFrameIndex];

	// End the command buffer
	VkResult status = vkEndCommandBuffer(frame->vkCommandBuffer);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkEndCommandBuffer returned {}, returning with status 0x{:X}", status, MGE_VULKAN_END_COMMAND_BUFFER_FAILED));
		return MGE_VULKAN_END_COMMAND_BUFFER_FAILED;
	}

	// Submit the command buffer to execute

	VkSubmitInfo submitDesc = {};
	submitDesc.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitDesc.commandBufferCount = 1;
	submitDesc.pCommandBuffers = &frame->vkCommandBuffer;

	status = vkResetFences(vkDevice, 1, &frame->inFlightFence);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkResetFences returned {}, returning with status 0x{:X}", status, MGE_VULKAN_RESET_FENCES_FAILED));
		return MGE_VULKAN_RESET_FENCES_FAILED;
	}

	status = vkQueueSubmit(vkGraphicsQueue, 1, &submitDesc, frame->inFlightFence);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkQueueSubmit returned {}, returning with status 0x{:X}", status, MGE_VULKAN_SUBMIT_QUEUE_FAILED));
		return MGE_VULKAN_SUBMIT_QUEUE_FAILED;
	}

	// Block until the fence is signaled(the command buffer is executed)
	// For init commands this is important as we mustn't call render commands whilst on an incomplete device state, because some initialization commands need to be executed by the GPU whilst using the command buffer

	status = vkWaitForFences(vkDevice, 1, &frame->inFlightFence, VK_TRUE, UINT64_MAX);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkWaitForFences returned {}, returning with status 0x{:X}", status, MGE_VULKAN_WAIT_FOR_FENCES_FAILED));
		return MGE_VULKAN_WAIT_FOR_FENCES_FAILED;
	}

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize)
{
	// Wait for the GPU to finish all of the work

	MGE_STATUS mgeStatus = WaitForDeviceIdle(device);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	// Destroy the old swapchain and components, reset their state

	for (size_t i = 0; i < device->renderProps.swapchainBufferCount; i++)
	{
		VulkanBackBufferResource* backBuffer = &backBuffers[i];

		if (backBuffer->depthImageView)
		{
			vkDestroyImageView(vkDevice, backBuffer->depthImageView, nullptr);
			backBuffer->depthImageView = VK_NULL_HANDLE;
		}

		if (backBuffer->depthImage)
		{
			vmaDestroyImage(vmaAllocator, backBuffer->depthImage, backBuffer->depthImageAlloc);
			backBuffer->depthImage = VK_NULL_HANDLE;
			backBuffer->depthImageAlloc = VK_NULL_HANDLE;
		}

		if (backBuffer->backBufferView)
		{
			vkDestroyImageView(vkDevice, backBuffer->backBufferView, nullptr);
			backBuffer->backBufferView = VK_NULL_HANDLE;
		}

		if (backBuffer->renderFinishedSemaphore)
		{
			vkDestroySemaphore(vkDevice, backBuffer->renderFinishedSemaphore, nullptr);
			backBuffer->renderFinishedSemaphore = VK_NULL_HANDLE;
		}

		backBuffer->backBufferImage = VK_NULL_HANDLE;
		backBuffer->backBufferLayout = {};
	}

	// Store the old swapchain in a separate ptr for later
	VkSwapchainKHR oldSwapchain = vkSwapchain;
	vkSwapchain = VK_NULL_HANDLE;

	// Get the new swapchain extent

	VkSurfaceCapabilitiesKHR surfaceCaps = {};

	VkResult status = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(selectedGPU.device, vkSurface, &surfaceCaps);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkGetPhysicalDeviceSurfaceCapabilitiesKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_CAPABILITIES_FAILED));
		return MGE_VULKAN_GET_PHYSICAL_DEVICE_SURFACE_CAPABILITIES_FAILED;
	}

	if (surfaceCaps.currentExtent.width != UINT32_MAX) surfaceExtent = surfaceCaps.currentExtent;
	else
	{
		surfaceExtent.width = std::clamp(newSize.x, surfaceCaps.minImageExtent.width, surfaceCaps.maxImageExtent.width);
		surfaceExtent.height = std::clamp(newSize.y, surfaceCaps.minImageExtent.height, surfaceCaps.maxImageExtent.height);
	}

	currentBackBufferIndex = 0;

	// Update the surface size inside the device render properties
	device->renderProps.surfaceResolution = { surfaceExtent.width, surfaceExtent.height };

	selectedGPU.surfaceCaps = surfaceCaps;

	// Recreate the swapchain with the new extent

	VkSwapchainCreateInfoKHR swapchainDesc = {};
	swapchainDesc.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	swapchainDesc.surface = vkSurface;
	swapchainDesc.minImageCount = device->renderProps.swapchainBufferCount;
	swapchainDesc.imageFormat = selectedGPU.surfaceFormat.format;
	swapchainDesc.imageColorSpace = selectedGPU.surfaceFormat.colorSpace;
	swapchainDesc.imageExtent = surfaceExtent;
	swapchainDesc.imageArrayLayers = 1;
	swapchainDesc.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	swapchainDesc.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	swapchainDesc.preTransform = selectedGPU.surfaceCaps.currentTransform;
	swapchainDesc.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	swapchainDesc.presentMode = vkPresentMode;
	swapchainDesc.clipped = VK_TRUE;
	swapchainDesc.oldSwapchain = oldSwapchain;

	status = vkCreateSwapchainKHR(vkDevice, &swapchainDesc, nullptr, &vkSwapchain);

	if (VK_ERROR(status))
	{
		LogString(std::format("vkCreateSwapchainKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_CREATE_SWAPCHAIN_FAILED));
		return MGE_VULKAN_CREATE_SWAPCHAIN_FAILED;
	}

	// Ensure the created swapchain buffer count matches the requested

	uint32_t imageCount = 0;
	status = vkGetSwapchainImagesKHR(vkDevice, vkSwapchain, &imageCount, nullptr);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkGetSwapchainImagesKHR returned {}, returning with status 0x{:X}", status, MGE_VULKAN_GET_SWAPCHAIN_IMAGE_COUNT_FAILED));
		return MGE_VULKAN_GET_SWAPCHAIN_IMAGE_COUNT_FAILED;
	}

	if (imageCount != device->renderProps.swapchainBufferCount) return MGE_VULKAN_NOT_ENOUGH_SWAPCHAIN_IMAGES_CREATED;

	// Destroy the old swapchain
	vkDestroySwapchainKHR(vkDevice, oldSwapchain, nullptr);
	oldSwapchain = VK_NULL_HANDLE;

	// Reset and Start the first command buffer to record some transition commands
	
	currentFrameIndex = 0;

	status = vkResetCommandBuffer(frames[currentFrameIndex].vkCommandBuffer, 0);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkResetCommandBuffer returned {}, returning with status 0x{:X}", status, MGE_VULKAN_RESET_COMMAND_BUFFER_FAILED));
		return MGE_VULKAN_RESET_COMMAND_BUFFER_FAILED;
	}

	VkCommandBufferBeginInfo cmdBeginDesc = {};
	cmdBeginDesc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

	status = vkBeginCommandBuffer(frames[currentFrameIndex].vkCommandBuffer, &cmdBeginDesc);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkBeginCommandBuffer returned {}, returning with status 0x{:X}", status, MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED));
		return MGE_VULKAN_BEGIN_COMMAND_BUFFER_FAILED;
	}

	// Recreate the backbuffer resources

	mgeStatus = CreateBackBufferResources(device);
	if (MGE_ERROR(mgeStatus)) return mgeStatus;

	if (device->renderProps.useDepthBuffer)
	{
		mgeStatus = CreateDepthBuffers(device);
		if (MGE_ERROR(mgeStatus)) return mgeStatus;
	}

	// Execute the transition commands using ExecuteInitCommands

	mgeStatus = ExecuteInitCommands(device);
	return mgeStatus;
}

MGE_STATUS VulkanBackend::WaitForDeviceIdle(GraphicsDevice*)
{
	if (vkDevice)
	{
		VkResult status = vkDeviceWaitIdle(vkDevice);
		if (VK_ERROR(status))
		{
			LogString(std::format("vkDeviceWaitIdle returned {}, returning with status 0x{:X}", status, MGE_VULKAN_WAIT_FOR_DEVICE_IDLE_FAILED));
			return MGE_VULKAN_WAIT_FOR_DEVICE_IDLE_FAILED;
		}
	}

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::ExecuteCommandList(GraphicsDevice* device)
{
	// Get the frame and backBuffer resources
	VulkanFrameResource* frame = &frames[currentFrameIndex];
	VulkanBackBufferResource* backBuffer = &backBuffers[currentBackBufferIndex];

	// End the command buffer
	VkResult status = vkEndCommandBuffer(frame->vkCommandBuffer);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkEndCommandBuffer returned {}, returning with status 0x{:X}", status, MGE_VULKAN_END_COMMAND_BUFFER_FAILED));
		return MGE_VULKAN_END_COMMAND_BUFFER_FAILED;
	}

	// Fill out the submission desc
	VkPipelineStageFlags waitStages[] = {
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
	};

	VkSubmitInfo submitDesc = {};
	submitDesc.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitDesc.waitSemaphoreCount = 1;
	submitDesc.pWaitSemaphores = &frame->imageAvailableSemaphore;
	submitDesc.pWaitDstStageMask = waitStages;
	submitDesc.commandBufferCount = 1;
	submitDesc.pCommandBuffers = &frame->vkCommandBuffer;
	submitDesc.signalSemaphoreCount = 1;
	submitDesc.pSignalSemaphores = &backBuffer->renderFinishedSemaphore;

	// Reset the fence
	status = vkResetFences(vkDevice, 1, &frame->inFlightFence);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkResetFences returned {}, returning with status 0x{:X}", status, MGE_VULKAN_RESET_FENCES_FAILED));
		return MGE_VULKAN_RESET_FENCES_FAILED;
	}

	// Submit the queue
	status = vkQueueSubmit(vkGraphicsQueue, 1, &submitDesc, frame->inFlightFence);
	if (VK_ERROR(status))
	{
		LogString(std::format("vkQueueSubmit returned {}, returning with status 0x{:X}", status, MGE_VULKAN_SUBMIT_QUEUE_FAILED));
		return MGE_VULKAN_SUBMIT_QUEUE_FAILED;
	}

	currentFrameIndex = (currentFrameIndex + 1) % device->renderProps.framesInFlight;

	// Do not wait for the command buffer to be executed, record a new one while the GPU is executing this one
	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Rendering functions

MGE_STATUS VulkanBackend::ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32)
{
	// Get the frame resource
	VulkanFrameResource* frame = &frames[currentFrameIndex];

	// Create the clear attachment
	VkClearAttachment attachment = {};
	attachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	attachment.colorAttachment = 0;
	attachment.clearValue.color.float32[0] = clearColorRGBA32.r / 255.0f;
	attachment.clearValue.color.float32[1] = clearColorRGBA32.g / 255.0f;
	attachment.clearValue.color.float32[2] = clearColorRGBA32.b / 255.0f;
	attachment.clearValue.color.float32[3] = clearColorRGBA32.a / 255.0f;

	// Create the clear rect
	VkClearRect clearRect = {};
	clearRect.rect.offset = { 0, 0 };
	clearRect.rect.extent = surfaceExtent;
	clearRect.baseArrayLayer = 0;
	clearRect.layerCount = 1;

	vkCmdClearAttachments(frame->vkCommandBuffer, 1, &attachment, 1, &clearRect);

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::ClearDepthBuffer(GraphicsDevice* device)
{
	// Get the frame resource
	VulkanFrameResource* frame = &frames[currentFrameIndex];

	// Create the clear attachment
	VkClearAttachment attachment = {};
	attachment.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
	attachment.clearValue.depthStencil.depth = device->renderProps.depthBufferClearValue;
	attachment.clearValue.depthStencil.stencil = 0;

	// Create the clear rect
	VkClearRect clearRect = {};
	clearRect.rect.offset = { 0, 0 };
	clearRect.rect.extent = surfaceExtent;
	clearRect.baseArrayLayer = 0;
	clearRect.layerCount = 1;

	vkCmdClearAttachments(frame->vkCommandBuffer, 1, &attachment, 1, &clearRect);

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Extension Loading

MGE_STATUS VulkanBackend::LoadInstanceFunctionPtrs(GraphicsDevice* device)
{
	// Function ptrs needed for Vulkan 1.0
	if (device->APIMinorVersion == 0)
	{
		// Load the function ptr to vkGetPhysicalDeviceFeatures2KHR
		pfnGetPhysicalDeviceFeatures2KHR = reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures2KHR>(vkGetInstanceProcAddr(vkInstance, "vkGetPhysicalDeviceFeatures2KHR"));

		if (!pfnGetPhysicalDeviceFeatures2KHR) return MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED;
	}

	// Function ptrs needed for Vulkan 1.1 and lower
	if (device->APIMinorVersion <= 1)
	{

	}

	// Function ptrs needed for Vulkan 1.2 and lower
	if (device->APIMinorVersion <= 2)
	{

	}

	// Function ptrs needed for Vulkan 1.3 and lower
	if (device->APIMinorVersion <= 3)
	{

	}

	// Function ptrs needed for Vulkan 1.4 and lower
	if (device->APIMinorVersion <= 4)
	{
		// Load the function ptr to vkCreateDebugUtilsMessengerEXT
		pfnCreateDebugUtilsMessengerEXT = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(vkInstance, "vkCreateDebugUtilsMessengerEXT"));

		if (!pfnCreateDebugUtilsMessengerEXT) return MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED;

		// Load the function ptr to vkDestroyDebugUtilsMessengerEXT
		pfnDestroyDebugUtilsMessengerEXT = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(vkInstance, "vkDestroyDebugUtilsMessengerEXT"));

		if (!pfnDestroyDebugUtilsMessengerEXT) return MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED;
	}

	return MGE_SUCCESS;
}

MGE_STATUS VulkanBackend::LoadDeviceFunctionPtrs(GraphicsDevice* device)
{
	// Function ptrs needed for Vulkan 1.0
	if (device->APIMinorVersion == 0)
	{
		
	}

	// Function ptrs needed for Vulkan 1.1 and lower
	if (device->APIMinorVersion <= 1)
	{

	}

	// Function ptrs needed for Vulkan 1.2 and lower
	if (device->APIMinorVersion <= 2)
	{
		// Load the function ptr to vkCmdPipelineBarrier2KHR
		pfnCmdPipelineBarrier2KHR = reinterpret_cast<PFN_vkCmdPipelineBarrier2KHR>(vkGetDeviceProcAddr(vkDevice, "vkCmdPipelineBarrier2KHR"));

		if (!pfnCmdPipelineBarrier2KHR) return MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED;

		// Load the function ptr to vkCmdBeginRenderingKHR
		pfnCmdBeginRenderingKHR = reinterpret_cast<PFN_vkCmdBeginRenderingKHR>(vkGetDeviceProcAddr(vkDevice, "vkCmdBeginRenderingKHR"));

		if (!pfnCmdBeginRenderingKHR) return MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED;

		// Load the function ptr to vkCmdEndRenderingKHR
		pfnCmdEndRenderingKHR = reinterpret_cast<PFN_vkCmdEndRenderingKHR>(vkGetDeviceProcAddr(vkDevice, "vkCmdEndRenderingKHR"));

		if (!pfnCmdEndRenderingKHR) return MGE_VULKAN_LOAD_INSTANCE_FUNCTION_FAILED;
	}

	// Function ptrs needed for Vulkan 1.3 and lower
	if (device->APIMinorVersion <= 3)
	{

	}

	// Function ptrs needed for Vulkan 1.4 and lower
	if (device->APIMinorVersion <= 4)
	{

	}

	return MGE_SUCCESS;
}

#pragma endregion

#pragma region Utility functions

VKAPI_ATTR VkBool32 VKAPI_CALL VulkanBackend::VulkanDebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT type, const VkDebugUtilsMessengerCallbackDataEXT* callbackData, void* userData)
{
	FILE* file = reinterpret_cast<FILE*>(const_cast<void*>(userData));

	LogLevel logLevel = {};
	switch (severity)
	{
	case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
	case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT: logLevel = LOG_LEVEL_INFO; break;
	case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT: logLevel = LOG_LEVEL_WARNING; break;
	case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT: logLevel = LOG_LEVEL_ERROR; break;
	default: logLevel = LOG_LEVEL_ERROR;
	};

	// Check the debug output location based on the ptr inside FILE*
	if (!file)
	{
		// Case 1: nullptr, means use default location
		LogString(callbackData->pMessage, logLevel, LOG_OUTPUT_TYPE_DEFAULT);
		return VK_TRUE;
	}
	else if (file == stdout || file == stderr)
	{
		// Case 2: stdout/stderr, means use stdio. LogString decides which to use based off the severity
		LogString(callbackData->pMessage, logLevel, LOG_OUTPUT_TYPE_STDIO);
		return VK_TRUE;
	}
	else
	{
		// Case 3: a logfile
		LogString(callbackData->pMessage, logLevel, LOG_OUTPUT_TYPE_FILE, file);
		return VK_TRUE;
	}

	return VK_TRUE;
}

VkFormat ConvertMGEFormatToVkFormat(MGE_FORMAT format)
{
	switch (format)
	{
	case MGE_FORMAT_UNKNOWN: return VK_FORMAT_UNDEFINED; break;
	case MGE_FORMAT_R8_UNORM: return VK_FORMAT_R8_UNORM; break;
	case MGE_FORMAT_R8_SNORM: return VK_FORMAT_R8_SNORM; break;
	case MGE_FORMAT_R8_UINT: return VK_FORMAT_R8_UINT; break;
	case MGE_FORMAT_R8_SINT: return VK_FORMAT_R8_SINT; break;
	case MGE_FORMAT_R8G8_UNORM: return VK_FORMAT_R8G8_UNORM; break;
	case MGE_FORMAT_R8G8_SNORM: return VK_FORMAT_R8G8_SNORM; break;
	case MGE_FORMAT_R8G8_UINT: return VK_FORMAT_R8G8_UINT; break;
	case MGE_FORMAT_R8G8_SINT: return VK_FORMAT_R8G8_SINT; break;
	case MGE_FORMAT_R8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM; break;
	case MGE_FORMAT_R8G8B8A8_SNORM: return VK_FORMAT_R8G8B8A8_SNORM; break;
	case MGE_FORMAT_R8G8B8A8_UINT: return VK_FORMAT_R8G8B8A8_UINT; break;
	case MGE_FORMAT_R8G8B8A8_SINT: return VK_FORMAT_R8G8B8A8_SINT; break;
	case MGE_FORMAT_R8G8B8A8_SRGB: return VK_FORMAT_R8G8B8A8_SRGB; break;
	case MGE_FORMAT_B8G8R8A8_UNORM: return VK_FORMAT_B8G8R8A8_UNORM; break;
	case MGE_FORMAT_B8G8R8A8_SRGB: return VK_FORMAT_B8G8R8A8_SRGB; break;
	case MGE_FORMAT_R16_UNORM: return VK_FORMAT_R16_UNORM; break;
	case MGE_FORMAT_R16_SNORM: return VK_FORMAT_R16_SNORM; break;
	case MGE_FORMAT_R16_UINT: return VK_FORMAT_R16_UINT; break;
	case MGE_FORMAT_R16_SINT: return VK_FORMAT_R16_SINT; break;
	case MGE_FORMAT_R16_FLOAT: return VK_FORMAT_R16_SFLOAT; break;
	case MGE_FORMAT_R16G16_UNORM: return VK_FORMAT_R16G16_UNORM; break;
	case MGE_FORMAT_R16G16_SNORM: return VK_FORMAT_R16G16_SNORM; break;
	case MGE_FORMAT_R16G16_UINT: return VK_FORMAT_R16G16_UINT; break;
	case MGE_FORMAT_R16G16_SINT: return VK_FORMAT_R16G16_SINT; break;
	case MGE_FORMAT_R16G16_FLOAT: return VK_FORMAT_R16G16_SFLOAT; break;
	case MGE_FORMAT_R16G16B16A16_UNORM: return VK_FORMAT_R16G16B16A16_UNORM; break;
	case MGE_FORMAT_R16G16B16A16_SNORM: return VK_FORMAT_R16G16B16A16_SNORM; break;
	case MGE_FORMAT_R16G16B16A16_UINT: return VK_FORMAT_R16G16B16A16_UINT; break;
	case MGE_FORMAT_R16G16B16A16_SINT: return VK_FORMAT_R16G16B16A16_SINT; break;
	case MGE_FORMAT_R16G16B16A16_FLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT; break;
	case MGE_FORMAT_R32_UINT: return VK_FORMAT_R32_UINT; break;
	case MGE_FORMAT_R32_SINT: return VK_FORMAT_R32_SINT; break;
	case MGE_FORMAT_R32_FLOAT: return VK_FORMAT_R32_SFLOAT; break;
	case MGE_FORMAT_R32G32_UINT: return VK_FORMAT_R32G32_UINT; break;
	case MGE_FORMAT_R32G32_SINT: return VK_FORMAT_R32G32_SINT; break;
	case MGE_FORMAT_R32G32_FLOAT: return VK_FORMAT_R32G32_SFLOAT; break;
	case MGE_FORMAT_R32G32B32_UINT: return VK_FORMAT_R32G32B32_UINT; break;
	case MGE_FORMAT_R32G32B32_SINT: return VK_FORMAT_R32G32B32_SINT; break;
	case MGE_FORMAT_R32G32B32_FLOAT: return VK_FORMAT_R32G32B32_SFLOAT; break;
	case MGE_FORMAT_R32G32B32A32_UINT: return VK_FORMAT_R32G32B32A32_UINT; break;
	case MGE_FORMAT_R32G32B32A32_SINT: return VK_FORMAT_R32G32B32A32_SINT; break;
	case MGE_FORMAT_R32G32B32A32_FLOAT: return VK_FORMAT_R32G32B32A32_SFLOAT; break;
	case MGE_FORMAT_D16_UNORM: return VK_FORMAT_D16_UNORM; break;
	case MGE_FORMAT_D32_FLOAT: return VK_FORMAT_D32_SFLOAT; break;
	case MGE_FORMAT_D16_UNORM_S8_UINT: return VK_FORMAT_D16_UNORM_S8_UINT; break;
	case MGE_FORMAT_D24_UNORM_S8_UINT: return VK_FORMAT_D24_UNORM_S8_UINT; break;
	case MGE_FORMAT_D32_FLOAT_S8_UINT: return VK_FORMAT_D32_SFLOAT_S8_UINT; break;
	case MGE_FORMAT_S8_UINT: return VK_FORMAT_S8_UINT; break;
	default: return VK_FORMAT_UNDEFINED;
	}
}

VkImageAspectFlags GetDepthStencilAspectFlags(VkFormat format)
{
	switch (format)
	{
	case VK_FORMAT_D16_UNORM:
	case VK_FORMAT_X8_D24_UNORM_PACK32:
	case VK_FORMAT_D32_SFLOAT:
		return VK_IMAGE_ASPECT_DEPTH_BIT;

	case VK_FORMAT_S8_UINT:
		return VK_IMAGE_ASPECT_STENCIL_BIT;

	case VK_FORMAT_D16_UNORM_S8_UINT:
	case VK_FORMAT_D24_UNORM_S8_UINT:
	case VK_FORMAT_D32_SFLOAT_S8_UINT:
		return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;

	default:
		return 0;
	}
}

#pragma endregion