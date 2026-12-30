#pragma once
#include <filesystem>

// Letter shortcuts require both modifiers so plain typing still reaches the game.
// A standalone function key is supported for existing custom configurations.
struct ToggleShortcut
{
	int key = 'F';
	bool ctrlShift = true;
};

// Read once per DLL load. The input layer takes a copy for each city.
struct Configuration
{
	bool enabled = true;
	bool console = true;
	bool logging = false;
	bool centerOrbit = true;
	bool axisAssist = true;
	bool doubleClickReset = true;
	int button = 4; // VK_MBUTTON
	ToggleShortcut toggle;
	float rotation = 0.25f;
	float tilt = 0.15f;
	float minimum = 15;
	float maximum = 85;
	float smoothingMs = 0;

	static Configuration Load(const std::filesystem::path& path);
};
