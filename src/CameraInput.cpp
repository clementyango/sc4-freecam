#include "CameraInput.h"
#include "CameraView.h"
#include "Logger.h"
#include <CommCtrl.h>
#include <windowsx.h>

void CameraInput::Start(HWND hwnd, const Configuration& settings)
{
	config = settings;
	enabled = config.enabled;
	window = hwnd;
	if (!window || !SetWindowSubclass(window, WindowProc, reinterpret_cast<UINT_PTR>(this), reinterpret_cast<DWORD_PTR>(this))) {
		window = nullptr;
		Logger::GetInstance().WriteLine(LogLevel::Error, "Unable to attach to game window.");
		return;
	}
	Logger::GetInstance().WriteLine(LogLevel::Info, "City controls attached.");
}

// Both city exit and application shutdown call Stop. The view may already
// be gone, so restore shared values without looking up a live camera here.
void CameraInput::Stop()
{
	Cancel();
	if (window) RemoveWindowSubclass(window, WindowProc, reinterpret_cast<UINT_PTR>(this));
	window = nullptr;
	toggleHeld = false;
	if (changed && !CameraView::RestoreTables())
		Logger::GetInstance().WriteLine(LogLevel::Error, "Failed to restore angle tables.");
	motion = {};
	changed = false;
}

void CameraInput::FinishDrag()
{
	// ReleaseCapture can synchronously send WM_CAPTURECHANGED. Clear dragging
	// first so finishing a normal drag does not also cancel its smoothing.
	bool release = dragging && GetCapture() == window;
	dragging = false;
	if (release) ReleaseCapture();
}

void CameraInput::Cancel()
{
	FinishDrag();
	clicked = false;
	motion.Cancel();
	pivot.reset();
	if (timer) KillTimer(window, timer);
	timer = 0;
}

void CameraInput::SetAngles(const Angles& angles)
{
	Cancel();
	motion.angles = angles;
	if (config.centerOrbit) pivot = CameraView().Center();
	Apply();
}

void CameraInput::Apply()
{
	// Apply may fail after updating one part of the camera. Keep cleanup
	// armed until a successful reset has restored all stock values.
	changed = true;
	CameraView view;
	if (!view.Apply(motion.angles, pivot)) {
		Cancel();
		Logger::GetInstance().WriteLine(LogLevel::Error, "Unable to refresh camera.");
		return;
	}
	changed = !(motion.angles == Angles{});
	if (config.logging) {
		auto zoom = std::min<size_t>(view.Zoom(), 4);
		Logger::GetInstance().WriteLineFormatted(LogLevel::Debug, "Zoom %u yaw %.2f pitch %.2f",
			static_cast<unsigned>(zoom + 1), motion.angles.yaw, motion.angles.pitch[zoom]);
	}
}

void CameraInput::Update()
{
	DWORD now = GetTickCount();
	// A timer failure must still deliver the requested movement. Consume
	// the full delta now because there will be no later smoothing tick.
	if (motion.Advance(static_cast<float>(now - lastUpdate), timer ? config.smoothingMs : 0, CameraView().Zoom()))
		Apply();
	lastUpdate = now;
	if (!motion.Pending() && timer) {
		KillTimer(window, timer);
		timer = 0;
	}
}

LRESULT CALLBACK CameraInput::WindowProc(HWND hwnd, UINT msg, WPARAM key, LPARAM data, UINT_PTR, DWORD_PTR ref)
{
	auto self = reinterpret_cast<CameraInput*>(ref);
	if (msg == WM_NCDESTROY) self->Stop();
	else if (self->Handle(msg, key, data)) return 0;
	// Unclaimed input continues through other subclasses and the game.
	return DefSubclassProc(hwnd, msg, key, data);
}

bool CameraInput::HandleToggle(UINT msg, LPARAM data)
{
	// Pair the release with a consumed press, even when Ctrl or Shift came up
	// first. Bit 30 records whether the key was already down (auto-repeat).
	if (msg == WM_KEYUP || msg == WM_SYSKEYUP) {
		const bool consumed = toggleHeld;
		toggleHeld = false;
		return consumed;
	}
	if (data & (1L << 30)) return toggleHeld;
	auto held = [](int vk) { return (GetKeyState(vk) & 0x8000) != 0; };
	if (held(VK_CONTROL) != config.toggle.ctrlShift || held(VK_SHIFT) != config.toggle.ctrlShift ||
		held(VK_MENU) || held(VK_LWIN) || held(VK_RWIN) || CameraView().Modal()) return false;

	toggleHeld = true;
	enabled = !enabled;
	if (!enabled) SetAngles({});
	Logger::GetInstance().WriteLine(LogLevel::Info, enabled ? "FreeCam on" : "FreeCam off");
	return true;
}

bool CameraInput::Handle(UINT msg, WPARAM key, LPARAM data)
{
	if (msg == WM_KILLFOCUS || msg == WM_CANCELMODE || (msg == WM_CAPTURECHANGED && dragging) ||
		(msg == WM_ACTIVATEAPP && !key)) Cancel();

	// Focus can move to another app before Windows delivers the key release.
	if (msg == WM_KILLFOCUS || (msg == WM_ACTIVATEAPP && !key)) toggleHeld = false;
	// Keep the shortcut available while mouse controls are off.
	if ((msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_SYSKEYUP) &&
		key == static_cast<WPARAM>(config.toggle.key) && HandleToggle(msg, data)) return true;
	if (!enabled) return false;
	if (dragging && msg == WM_MOUSEWHEEL) return true;
	if (msg == WM_MOUSEWHEEL || msg == WM_RBUTTONDOWN || msg == WM_KEYDOWN) {
		if (!dragging && motion.Pending()) Cancel();
	}
	if (msg == WM_TIMER && timer && key == timer) {
		if (CameraView().Modal()) Cancel();
		else Update();
		return true;
	}

	UINT down = config.button == VK_LBUTTON ? WM_LBUTTONDOWN :
		config.button == VK_RBUTTON ? WM_RBUTTONDOWN : WM_MBUTTONDOWN;
	POINT pos{ GET_X_LPARAM(data), GET_Y_LPARAM(data) };
	// All three buttons have consecutive down, up and double-click messages.
	if (msg == down || msg == down + 2) {
		if (!CameraView().HitTest(pos.x, pos.y)) {
			clicked = false;
			return false;
		}
		if (config.doubleClickReset && clicked && GetTickCount() - lastClick <= GetDoubleClickTime() &&
			std::abs(pos.x - click.x) <= GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
			std::abs(pos.y - click.y) <= GetSystemMetrics(SM_CYDOUBLECLK) / 2) {
			SetAngles({});
			return true;
		}
		clicked = moved = horizontal = false;
		// Pick once. Repeating the pick after every update would feed terrain
		// rounding errors back into the next frame and move the orbit centre.
		pivot = config.centerOrbit ? CameraView().Center() : std::nullopt;
		if (config.logging && pivot) Logger::GetInstance().WriteLineFormatted(LogLevel::Debug,
			"Orbit pivot %.2f %.2f %.2f", pivot->x, pivot->y, pivot->z);
		start = last = pos;
		SetCapture(window);
		dragging = GetCapture() == window;
		if (config.logging && dragging) Logger::GetInstance().WriteLine(LogLevel::Debug, "Map button down.");
		return dragging;
	}
	if (!dragging || (msg != WM_MOUSEMOVE && msg != down + 1)) return false;
	if (CameraView().Modal()) {
		Cancel();
		return false;
	}
	const auto dx = std::abs(pos.x - start.x);
	const auto dy = std::abs(pos.y - start.y);
	// Five client pixels separate a drag from click jitter. Prefer yaw
	// when the initial motion is at least three times wider than tall.
	if (!moved && std::max(dx, dy) >= 5) {
		moved = true;
		horizontal = config.axisAssist && dx >= 3 * dy;
	}
	// Ignore small vertical drift on a sideways stroke. A deliberate change
	// of direction unlocks tilt without replaying the ignored movement.
	if (horizontal && dy > 8 && dy * 2 > dx) horizontal = false;
	if (moved && (pos.x != last.x || pos.y != last.y)) {
		motion.Drag(pos.x - last.x, horizontal ? 0 : pos.y - last.y, CameraView().Zoom(), config);
		last = pos;
		if (!timer) {
			lastUpdate = GetTickCount();
			// Coalesce mouse messages on the game thread. The requested
			// 10 ms interval is a scheduling hint, not a frame rate.
			timer = SetTimer(window, reinterpret_cast<UINT_PTR>(this), 10, nullptr);
			if (!timer) Update();
		}
	}
	if (msg == down + 1) {
		clicked = !moved;
		lastClick = GetTickCount();
		click = pos;
		FinishDrag();
		if (!config.smoothingMs && motion.Pending()) Update();
	}
	return true;
}
