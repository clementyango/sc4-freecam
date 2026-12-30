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
	SendMessageW(hwnd, WM_KEYDOWN, VK_F8, 0);
	SendMessageW(hwnd, WM_KEYDOWN, VK_F8, 1L << 30);
	drag();
	assert(drawn == Angles{});
	SendMessageW(hwnd, WM_KEYDOWN, VK_F8, 0);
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
	DestroyWindow(hwnd);
}
