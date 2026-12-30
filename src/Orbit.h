#pragma once
#include <cmath>
#include <numbers>

struct Point3
{
	float x, y, z;
};

// The stored camera target is on a reference plane below the visible terrain.
// Project the fixed terrain point back onto that plane along the new sightline.
// Positive game yaw is counter-clockwise, native quarter turns run clockwise.
// X and Z span the map. Y is elevation. The native orientation zero
// starts one quarter-turn ahead of the mathematical X axis.
inline Point3 OrbitTarget(Point3 pivot, float planeY, unsigned orientation, float yawRadians, float pitchRadians)
{
	float heading = (orientation + 1) * (std::numbers::pi_v<float> / 2) + yawRadians;
	float distance = (pivot.y - planeY) / std::tan(pitchRadians);
	return {pivot.x - std::cos(heading) * distance, planeY, pivot.z - std::sin(heading) * distance};
}
