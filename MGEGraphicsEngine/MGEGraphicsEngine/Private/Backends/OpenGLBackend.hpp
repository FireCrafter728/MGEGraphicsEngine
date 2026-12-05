#pragma once

#include <MGE\Types.hpp>

namespace MGE
{
	class OpenGLBackend
	{
	public:
		MGE_STATUS InitializeBackend(GraphicsDevice* device);
		MGE_STATUS ReleaseBackend(GraphicsDevice* device);
		MGE_STATUS WaitForDeviceIdle(GraphicsDevice* device);

		MGE_STATUS BeginCommandBuffer(GraphicsDevice* device); // Compatibility-only, no actual operations done
		MGE_STATUS BeginFrame(GraphicsDevice* device); // Compatibility-only, no actual operations done
		MGE_STATUS Present(GraphicsDevice* device); // Swap swapchain buffers
		MGE_STATUS ExecuteInitCommands(GraphicsDevice* device); // Compatibility-only, no actual operations done

		MGE_STATUS ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32); // Clear the screen to a clear color
		MGE_STATUS ClearDepthBuffer(GraphicsDevice* device); // Clear the depth buffer

	private:
		// Private functions
		MGE_STATUS InitializeContextWin32(GraphicsDevice* device);
		static void* LoadOpenGLFunc(const char* name);

	private:
		HGLRC windowContext = nullptr;
		HDC windowDC = nullptr;
	};
}