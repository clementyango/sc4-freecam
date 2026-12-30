#pragma once
#include "Configuration.h"
#include <algorithm>
#include <array>
#include <cmath>

struct Angles
{
	float yaw = 22.5f;
	std::array<float, 5> pitch{30, 35, 40, 45, 45};
	bool operator==(const Angles&) const = default;
};

// Keep pending yaw unwrapped so a fast drag past 180 degrees keeps its direction.
class CameraMotion
{
public:
	Angles angles;
	void Cancel() { yawLeft = pitchLeft = 0; }
	bool Pending() const { return yawLeft != 0 || pitchLeft != 0; }

	void Drag(int dx, int dy, size_t zoom, const Configuration& c)
	{
		yawLeft += dx * c.rotation;
		if (dy) {
			float current = angles.pitch[std::min(zoom, angles.pitch.size() - 1)];
			float target = std::clamp(current + pitchLeft - dy * c.tilt, c.minimum, c.maximum);
			pitchLeft = target - current;
		}
	}

	bool Advance(float elapsedMs, float smoothingMs, size_t zoom)
	{
		if (!Pending()) return false;
		float fraction = smoothingMs > 0 ? -std::expm1(-elapsedMs / smoothingMs) : 1;
		auto step = [fraction](float& left) {
			float change = std::abs(left) < 0.001f ? left : left * fraction;
			left -= change;
			return change;
		};
		angles.yaw = std::remainder(angles.yaw + step(yawLeft), 360.0f);
		if (pitchLeft != 0) {
			float current = angles.pitch[std::min(zoom, angles.pitch.size() - 1)];
			angles.pitch.fill(current + step(pitchLeft));
		}
		return true;
	}

private:
	float yawLeft = 0;
	float pitchLeft = 0;
};
