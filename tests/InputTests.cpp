// Exercise the real subclass on a private, message-only window. The game is
// absent here. Replace only the renderer boundary with a recording test double.
#include "CameraInput.h"
#include "CameraView.h"
#include <cassert>

namespace
{
	Angles drawn;
	int frames = 0;
	bool modal = false;
	bool restored = false;
}

CameraView::CameraView() = default;
CameraView::~CameraView() = default;
bool CameraView::Modal() const { return modal; }
bool CameraView::HitTest(int x, int y) const { return !modal && x >= 100 && y >= 100; }
size_t CameraView::Zoom() const { return 2; }
std::optional<Point3> CameraView::Center() const { return Point3{200, 250, 200}; }
bool CameraView::Apply(const Angles& angles, const std::optional<Point3>& pivot) const
{
	assert(pivot && pivot->y == 250);
	++frames;
	drawn = angles;
	return true;
}
bool CameraView::RestoreTables() { restored = true; return true; }

void InputTests()
{
	auto hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
	assert(hwnd);
	CameraInput input;
	input.Start(hwnd, {});
	auto mouse = [hwnd](UINT msg, int x, int y) {
		SendMessageW(hwnd, msg, 0, MAKELPARAM(x, y));
	};
	auto drag = [&]() {
		mouse(WM_MBUTTONDOWN, 200, 200);
		mouse(WM_MOUSEMOVE, 280, 160);
		mouse(WM_MBUTTONUP, 300, 150);
	};
	mouse(WM_MBUTTONDOWN, 10, 10);
	mouse(WM_MBUTTONUP, 150, 150);
	assert(frames == 0);
	modal = true;
	drag();
	assert(frames == 0);
	modal = false;
	drag();
	assert(frames == 1 && drawn.yaw == 47.5f && drawn.pitch[2] == 47.5f);
	assert(GetCapture() != hwnd);
	mouse(WM_MBUTTONDOWN, 200, 200);
	mouse(WM_MBUTTONUP, 200, 200);
	mouse(WM_MBUTTONDBLCLK, 200, 200);
	mouse(WM_MBUTTONUP, 200, 200);
	assert(frames == 2 && drawn == Angles{});
	mouse(WM_MBUTTONDOWN, 200, 200);
	mouse(WM_MOUSEMOVE, 280, 160);
	SendMessageW(hwnd, WM_KILLFOCUS, 0, 0);
	mouse(WM_MBUTTONUP, 300, 150);
	assert(frames == 2 && GetCapture() != hwnd);
	// SetKeyboardState affects only this test thread's input queue.
	BYTE saved[256]{};
	assert(GetKeyboardState(saved));
	auto modifiers = [](bool ctrl, bool shift, bool alt = false) {
		BYTE state[256]{};
		state[VK_CONTROL] = ctrl ? 0x80 : 0;
		state[VK_SHIFT] = shift ? 0x80 : 0;
		state[VK_MENU] = alt ? 0x80 : 0;
		assert(SetKeyboardState(state));
	};
	auto press = [hwnd](int vk) {
		SendMessageW(hwnd, WM_KEYDOWN, vk, 0);
		SendMessageW(hwnd, WM_KEYUP, vk, 0);
	};
	modifiers(false, false);
	press(VK_F8);
	press('F');
	modifiers(true, false);
	press('F');
	modifiers(false, true);
	press('F');
	modifiers(true, true, true);
	press('F');
	modifiers(true, true);
	modal = true;
	press('F');
	modal = false;
	assert(frames == 2);
	SendMessageW(hwnd, WM_KEYDOWN, 'F', 0);
	SendMessageW(hwnd, WM_KEYDOWN, 'F', 1L << 30);
	modifiers(false, false);
	SendMessageW(hwnd, WM_KEYUP, 'F', 0);
	drag();
	assert(frames == 3 && drawn == Angles{});
	modifiers(true, true);
	press('F');
	assert(SetKeyboardState(saved));
	drag();
	assert(drawn.yaw == 47.5f);
	mouse(WM_MBUTTONDOWN, 200, 200);
	mouse(WM_MOUSEMOVE, 225, 202);
	mouse(WM_MBUTTONUP, 300, 212);
	assert(drawn.yaw == 72.5f && drawn.pitch[2] == 47.5f);
	input.Stop();
	assert(restored);
	int stopped = frames;
	drag();
	assert(frames == stopped);
	// An explicit legacy binding still takes precedence over the new default.
	Configuration legacy;
	legacy.toggle = {VK_F11, false};
	input.Start(hwnd, legacy);
	modifiers(true, true);
	press('F');
	modifiers(false, false);
	assert(frames == stopped);
	press(VK_F11);
	drag();
	assert(frames == stopped + 1 && drawn == Angles{});
	assert(SetKeyboardState(saved));
	input.Stop();
	DestroyWindow(hwnd);
}
