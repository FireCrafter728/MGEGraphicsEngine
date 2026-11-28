#pragma once

#include <MGE\Types.hpp>

namespace MGE
{
	class MGE_API MGEEngine
	{
	public:
		MGE_STATUS InitializeDevice(const MGEInitDesc* initDesc, GraphicsDevice** graphicsDeviceOut);
		MGE_STATUS DestroyDevice(GraphicsDevice** graphicsDevice);
	private:
		
	};
}