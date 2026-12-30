#pragma once
#include "CameraMotion.h"
#include <cstdint>
#include <optional>
#include "Orbit.h"

class cISC4View3DWin;

// A short-lived reference to the current city's 3D view. Renderer and
// camera pointers are borrowed and never cached across city transitions.
class CameraView
{
public:
	CameraView();
	~CameraView();
	CameraView(const CameraView&) = delete;
	CameraView& operator=(const CameraView&) = delete;

	bool HitTest(int x, int y) const;
	bool Modal() const;
	size_t Zoom() const;
	std::optional<Point3> Center() const;
	bool Apply(const Angles& angles, const std::optional<Point3>& pivot) const;
	static bool Compatible();
	static bool RestoreTables();

private:
	cISC4View3DWin* view = nullptr;
};
