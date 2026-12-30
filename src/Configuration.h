#pragma once
#include <filesystem>

struct Configuration
{
	bool enabled = true;
	bool console = true;
	bool logging = false;
	bool centerOrbit = true;
	bool axisAssist = true;
	bool doubleClickReset = true;
	int button = 4; // VK_MBUTTON
	int toggleKey = 0x77; // F8
	float rotation = 0.25f;
	float tilt = 0.15f;
	float minimum = 15;
	float maximum = 85;
	float smoothingMs = 0;

	static Configuration Load(const std::filesystem::path& path);
};
