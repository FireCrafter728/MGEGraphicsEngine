#pragma once

#include <MGE\MGEEngine.hpp>

#define NOMINMAX
#define _WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <print>
#include <memory>
#include <chrono>

struct GlobalContext
{
	MGE::GraphicsAPI TestingAPI;
	uint16_t TestingAPIMajorVersion, TestingAPIMinorVersion;

	HINSTANCE hInstance;
	HWND hWnd;

	bool isRunning;

	std::shared_ptr<MGE::MGEEngine> engine;

	MGE::GraphicsDevice* device;

	glm::u32vec2 pendingSize;
	bool resizePending = false;
	bool currentlyResizing = false;
};