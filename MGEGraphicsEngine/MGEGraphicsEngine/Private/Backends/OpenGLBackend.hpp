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
		MGE_STATUS ResizeSwapchain(GraphicsDevice* device, glm::u32vec2 newSize); // Resize the viewport

		MGE_STATUS ClearScreen(GraphicsDevice* device, glm::u8vec4 clearColorRGBA32); // Clear the screen to a clear color
		MGE_STATUS ClearDepthBuffer(GraphicsDevice* device); // Clear the depth buffer

	private:
		// Private functions
		static void* LoadOpenGLFunc(const char* name);
		static void CALLBACK OpenGLDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam);

	private:
		HGLRC windowContext = nullptr;
		HDC windowDC = nullptr;
	};
}