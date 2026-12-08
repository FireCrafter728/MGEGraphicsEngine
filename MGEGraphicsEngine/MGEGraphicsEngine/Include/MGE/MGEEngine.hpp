#pragma once

#include <MGE\Types.hpp>

namespace MGE
{
	class MGE_API MGEEngine
	{
	public:
		// ------------------------- //
		// GraphicsDevice management //
		// ------------------------- //

		// Create a GraphicsDevice and initialize the requested Graphics API
		MGE_STATUS InitializeDevice(const MGEInitDesc* initDesc, GraphicsDevice** graphicsDeviceOut);

		// Release a GraphicsDevice and destroy it
		MGE_STATUS DestroyDevice(GraphicsDevice** graphicsDevice);

		MGE_STATUS WaitForDeviceIdle(GraphicsDevice* device);

		// --------------------------------------- //
		// Command buffer and swapchain management //
		// --------------------------------------- //

		// Begin the command buffer for the device.
		// NOTE: For OpenGL and DirectX11 this has no effect as those APIs don't provide access to their command buffers.
		MGE_STATUS BeginCommandBuffer(GraphicsDevice* device);

		// Synchronize the fences and semaphores with the new swapchain buffer.
		// NOTE: For OpenGL and DirectX11 this has no effect as those APIs don't require any extra setup after swapping the swapchain buffers.
		MGE_STATUS BeginFrame(GraphicsDevice* device);

		// Swap the swapchain buffers
		MGE_STATUS Present(GraphicsDevice* device);

		// Execute initialization commands
		// NOTE: For OpenGL and DirectX11 this has no effect as those APIs don't support explicit command lists/buffers(or immediate device context is being used instead of deferred).
		MGE_STATUS ExecuteInitCommands(GraphicsDevice* device);

		// Resize the swapchain to the new size of the window
		MGE_STATUS ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize);

		// ---------------- //
		// Drawing commands //
		// ---------------- //

		// Clear the swapchain buffer with a fixed color(input format 32-bit RGBA)
		MGE_STATUS ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32);

		// Clear the depth buffer
		MGE_STATUS ClearDepthBuffer(GraphicsDevice* device);

		// ---------------- //
		// Helper functions //
		// ---------------- //
		std::string ConvertStatusToStr(MGE_STATUS status);
	};
}