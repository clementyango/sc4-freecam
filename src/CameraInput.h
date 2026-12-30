#pragma once
#include "CameraMotion.h"
#include "Orbit.h"
#include <optional>
#include <Windows.h>

// Owns one city window subscription and the gesture in progress. All calls
// run on the thread that owns the game window, including timer callbacks.
class CameraInput
{
public:
	void Start(HWND hwnd, const Configuration& settings);
	void Stop();
	void SetAngles(const Angles& angles);
	const Angles& Current() const { return motion.angles; }

private:
	static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
	bool Handle(UINT msg, WPARAM key, LPARAM data);
	bool HandleToggle(UINT msg, LPARAM data);
	void Cancel();
	void FinishDrag();
	void Apply();
	void Update();

	Configuration config;
	CameraMotion motion;
	std::optional<Point3> pivot;
	bool horizontal = false;
	HWND window = nullptr;
	UINT_PTR timer = 0;
	bool enabled = true;
	bool toggleHeld = false;
	bool dragging = false;
	bool moved = false;
	bool clicked = false;
	bool changed = false;
	POINT start{}, last{}, click{};
	DWORD lastClick = 0, lastUpdate = 0;
};
