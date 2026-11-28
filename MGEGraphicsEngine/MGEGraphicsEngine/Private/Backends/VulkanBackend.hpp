#pragma once

#include <MGE\Types.hpp>

namespace MGE
{
	class VulkanBackend
	{
	public:
		MGE_STATUS InitializeBackend(GraphicsDevice* device);
		MGE_STATUS ReleaseBackend(GraphicsDevice* device);
	};
}
