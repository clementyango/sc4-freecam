#include "Configuration.h"
#include <Windows.h>
#include <cmath>
#include <cwchar>
#include <iterator>

Configuration Configuration::Load(const std::filesystem::path& path)
{
	Configuration c;
	wchar_t buf[64];
	auto read = [&](const wchar_t* section, const wchar_t* key) {
		DWORD count = GetPrivateProfileStringW(section, key, L"", buf, 64, path.c_str());
		// A truncated token might still parse as a valid setting. Reject it.
		if (count == 63) buf[0] = 0;
	};
	auto flag = [&](const wchar_t* section, const wchar_t* key, bool fallback) {
		read(section, key);
		if (!_wcsicmp(buf, L"true") || !wcscmp(buf, L"1")) return true;
		if (!_wcsicmp(buf, L"false") || !wcscmp(buf, L"0")) return false;
		return fallback;
	};
	auto number = [&](const wchar_t* key, float fallback, float min, float max) {
		read(L"Camera", key);
		wchar_t* end;
		float n = std::wcstof(buf, &end);
		return end != buf && !*end && std::isfinite(n) && n >= min && n <= max ? n : fallback;
	};

	c.enabled = flag(L"General", L"Enabled", c.enabled);
	c.console = flag(L"General", L"EnableConsoleCommands", c.console);
	c.logging = flag(L"General", L"EnableLogging", c.logging);
	c.doubleClickReset = flag(L"Controls", L"DoubleClickReset", c.doubleClickReset);
	read(L"Controls", L"RotateButton");
	if (!_wcsicmp(buf, L"Right")) c.button = VK_RBUTTON;
	if (!_wcsicmp(buf, L"Left")) c.button = VK_LBUTTON;
	read(L"Controls", L"ToggleKey");
	// Parse the complete value or leave the default intact. In particular,
	// a misspelled chord must never degrade to a bare letter.
	constexpr wchar_t prefix[] = L"Ctrl+Shift+";
	constexpr size_t length = std::size(prefix) - 1;
	if (std::wcslen(buf) == length + 1 && !_wcsnicmp(buf, prefix, length)) {
		wchar_t letter = buf[length];
		if (letter >= L'a' && letter <= L'z') letter -= L'a' - L'A';
		if (letter >= L'A' && letter <= L'Z') c.toggle = {letter, true};
	} else {
		for (int i = 0; i < 12; ++i) {
			if (!_wcsicmp(buf, (L"F" + std::to_wstring(i + 1)).c_str())) {
				c.toggle = {VK_F1 + i, false};
				break;
			}
		}
	}
	c.centerOrbit = flag(L"Camera", L"CenterOrbit", c.centerOrbit);
	c.axisAssist = flag(L"Camera", L"AxisAssist", c.axisAssist);
	c.rotation = number(L"RotationSensitivity", c.rotation, 0.01f, 5);
	c.tilt = number(L"TiltSensitivity", c.tilt, 0.01f, 5);
	if (flag(L"Camera", L"InvertHorizontal", false)) c.rotation *= -1;
	if (flag(L"Camera", L"InvertVertical", false)) c.tilt *= -1;
	c.minimum = number(L"MinimumPitch", c.minimum, 1, 89);
	c.maximum = number(L"MaximumPitch", c.maximum, 1, 89);
	if (c.minimum >= c.maximum) {
		c.minimum = Configuration{}.minimum;
		c.maximum = Configuration{}.maximum;
	}
	c.smoothingMs = number(L"SmoothingMs", 0, 0, 500);
	return c;
}
