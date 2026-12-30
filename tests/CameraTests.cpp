#include "CameraMotion.h"
#include "Orbit.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <Windows.h>

void InputTests();

int main()
{
	Point3 pivot{300, 250, 600};
	for (unsigned orientation = 0; orientation < 4; ++orientation) {
		for (int yaw = -180; yaw <= 180; yaw += 5) {
			for (int tilt = 15; tilt <= 85; tilt += 5) {
				const float rad = std::numbers::pi_v<float> / 180;
				auto t = OrbitTarget(pivot, 0, orientation, -yaw * rad, tilt * rad);
				float h = (90 * (orientation + 1.0f) - yaw) * rad;
				float r = 250 / std::tan(tilt * rad);
				assert(std::abs(t.x + r * std::cos(h) - pivot.x) < 0.002f);
				assert(std::abs(t.z + r * std::sin(h) - pivot.z) < 0.002f);
			}
		}
	}
	Configuration c;
	CameraMotion a;
	a.Drag(1440, 0, 2, c);
	a.Advance(16, 0, 2);
	assert(a.angles == Angles{});
	a.Drag(-90, -100, 2, c);
	a.Advance(16, 0, 2);
	assert(a.angles.yaw == 0 && a.angles.pitch[0] == 55);
	a.Drag(0, 1000, 5, c);
	a.Advance(16, 0, 5);
	assert(a.angles.pitch.back() == 15);
	a.Drag(0, -1000, 5, c);
	a.Advance(16, 0, 5);
	assert(a.angles.pitch.front() == 85);
	a.Drag(20, 20, 1, c);
	a.Cancel();
	assert(!a.Advance(16, 0, 1));

	CameraMotion b, d;
	b.Drag(1000, -75, 3, c);
	d = b;
	b.Advance(32, 60, 3);
	d.Advance(16, 60, 3);
	d.Advance(16, 60, 3);
	assert(b.angles.yaw > 22.5f);
	assert(std::abs(b.angles.yaw - d.angles.yaw) < 0.001f);
	assert(std::abs(b.angles.pitch[3] - d.angles.pitch[3]) < 0.001f);
	for (int i = 0; i < 100; ++i) b.Advance(16, 60, 3);
	assert(!b.Pending() && std::abs(b.angles.yaw + 87.5f) < 0.001f);

	auto path = std::filesystem::absolute("out/CameraTests.ini");
	std::ofstream(path) << "[Controls]\nRotateButton=Right\nToggleKey=F11\n[Camera]\n"
		"MinimumPitch=80\nMaximumPitch=10\nRotationSensitivity=nan\nTiltSensitivity=1.2bad\nInvertVertical=true\n";
	auto parsed = Configuration::Load(path);
	assert(parsed.button == VK_RBUTTON && parsed.toggleKey == VK_F11);
	assert(parsed.minimum == 15 && parsed.maximum == 85);
	assert(parsed.rotation == 0.25f && parsed.tilt == -0.15f);
	std::filesystem::remove(path);
	assert(Configuration::Load(path).enabled);
	InputTests();
	std::cout << "Camera, input and configuration tests passed.\n";
}
