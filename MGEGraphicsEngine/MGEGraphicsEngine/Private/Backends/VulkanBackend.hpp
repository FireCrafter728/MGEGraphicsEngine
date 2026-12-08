#pragma once

#include <MGE\Types.hpp>

namespace MGE
{
	struct CompatiblePhysicalDeviceDesc
	{
		VkPhysicalDevice device;

		VkPhysicalDeviceProperties devProps;
		VkSurfaceCapabilitiesKHR surfaceCaps;
		VkSurfaceFormatKHR surfaceFormat;

		std::vector<VkQueueFamilyProperties> queueFamilies;
		uint32_t selectedQueueFamily;

		int32_t score;
	};

	struct VulkanFrameResource
	{
		VkCommandBuffer vkCommandBuffer = VK_NULL_HANDLE;
		VkSemaphore imageAvailableSemaphore = VK_NULL_HANDLE;
		VkFence inFlightFence = VK_NULL_HANDLE;
	};

	struct VulkanBackBufferResource
	{
		VkImage backBufferImage = VK_NULL_HANDLE;
		VkImageView backBufferView = VK_NULL_HANDLE;
		VkImageLayout backBufferLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		VkSemaphore renderFinishedSemaphore = VK_NULL_HANDLE;

		VkImage depthImage = VK_NULL_HANDLE;
		VmaAllocation depthImageAlloc = VK_NULL_HANDLE;
		VkImageView depthImageView = VK_NULL_HANDLE;
	};

	class VulkanBackend
	{
	public:
		MGE_STATUS InitializeBackend(GraphicsDevice* device);
		MGE_STATUS ReleaseBackend(GraphicsDevice* device);
		MGE_STATUS WaitForDeviceIdle(GraphicsDevice* device);

		MGE_STATUS BeginCommandBuffer(GraphicsDevice* device); // Start the current command buffer
		MGE_STATUS BeginFrame(GraphicsDevice* device); // Setup the swapchain images for render commands
		MGE_STATUS Present(GraphicsDevice* device); // Swap swapchain buffers
		MGE_STATUS ExecuteInitCommands(GraphicsDevice* device); // Execute the initialization commands in the command buffer
		MGE_STATUS ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize);

		MGE_STATUS ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32); // Clear the screen to a clear color
		MGE_STATUS ClearDepthBuffer(GraphicsDevice* device); // Clear the depth buffer

	private:
		// Private functions
		MGE_STATUS SelectPhysicalDevice(GraphicsDevice* device, std::vector<const char*> requestedDeviceExtensions);
		MGE_STATUS CreateBackBufferResources(GraphicsDevice* device);
		MGE_STATUS CreateDepthBuffers(GraphicsDevice* device);

		MGE_STATUS ExecuteCommandList(GraphicsDevice* device);

		MGE_STATUS LoadInstanceFunctionPtrs(GraphicsDevice* device);
		MGE_STATUS LoadDeviceFunctionPtrs(GraphicsDevice* device);

		static VKAPI_ATTR VkBool32 VKAPI_CALL VulkanDebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT type, const VkDebugUtilsMessengerCallbackDataEXT* callbackData, void* userData);

	private:
		// Vulkan ptrs
		VkInstance vkInstance = VK_NULL_HANDLE;
		VkSurfaceKHR vkSurface = VK_NULL_HANDLE;
		VkDevice vkDevice = VK_NULL_HANDLE;
		VkQueue vkGraphicsQueue = VK_NULL_HANDLE;
		VkCommandPool vkCommandPool = VK_NULL_HANDLE;
		VkSwapchainKHR vkSwapchain = VK_NULL_HANDLE;
		VkDescriptorPool vkDescPool = VK_NULL_HANDLE;
		VkDebugUtilsMessengerEXT vkDebugUtils = VK_NULL_HANDLE;

		VmaAllocator vmaAllocator = VK_NULL_HANDLE;

		// Vulkan structs
		VkApplicationInfo appInfo = {};
		CompatiblePhysicalDeviceDesc selectedGPU = {};
		VkExtent2D surfaceExtent = {};
		VkPresentModeKHR vkPresentMode;

		// Resources
		std::vector<VulkanFrameResource> frames;
		std::vector<VulkanBackBufferResource> backBuffers;

		uint32_t currentFrameIndex = 0, currentBackBufferIndex = 0;

	private:
		// Instance function ptrs for Vulkan extensions
		PFN_vkGetPhysicalDeviceFeatures2KHR pfnGetPhysicalDeviceFeatures2KHR = VK_NULL_HANDLE;
		PFN_vkCreateDebugUtilsMessengerEXT pfnCreateDebugUtilsMessengerEXT = VK_NULL_HANDLE;
		PFN_vkDestroyDebugUtilsMessengerEXT pfnDestroyDebugUtilsMessengerEXT = VK_NULL_HANDLE;

		// Device function ptrs for Vulkan extensions
		PFN_vkCmdPipelineBarrier2KHR pfnCmdPipelineBarrier2KHR = VK_NULL_HANDLE;
		PFN_vkCmdBeginRenderingKHR pfnCmdBeginRenderingKHR = VK_NULL_HANDLE;
		PFN_vkCmdEndRenderingKHR pfnCmdEndRenderingKHR = VK_NULL_HANDLE;
	};
}
