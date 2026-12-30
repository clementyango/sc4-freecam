// Camera lookup and 1.1.641 addresses adapted from memo33's 3D Camera DLL.
// See LICENSE.txt and Third Party Notices.txt for upstream notices.
#include "CameraView.h"
#include "Logger.h"
#include "GZServPtrs.h"
#include "cISC4App.h"
#include "cIGZWin.h"
#include "cIGZWinMgr.h"
#include "cISC4View3DWin.h"
#include "cISC43DRender.h"
#include <Windows.h>
#include <cstring>
#include <numbers>

// Partial 32-bit game layout. Never construct or allocate this type.
// Padding spans fields that FreeCam does not need to interpret.
// See docs/TECHNICAL.md for the offset map and compatibility assumptions.
class cSC4CameraControl
{
public:
	uint32_t reserved[0x11];
	Point3 target;
	uint32_t padding[0x2e];
	uint32_t zoom;
	uint32_t orientation;
	uint32_t unknown[2];
	float yaw;
	float pitch;
	uint32_t remaining[5];
	float worldUnitsPerPixel;
};
static_assert(offsetof(cSC4CameraControl, worldUnitsPerPixel) == 0x134);
static_assert(offsetof(cSC4CameraControl, target) == 0x44);
static_assert(sizeof(void*) == 4 && offsetof(cSC4CameraControl, yaw) == 0x118);

namespace
{
	// Both the renderer and camera use five entries. Zoom 6 magnifies level 5.
	struct Tables
	{
		float yaw[5];
		float pitch[5];
	};
	// Renderer table first, camera table second. The order matters because
	// the camera's untouched yaw entries supply the fixed projection scale.
	constexpr uintptr_t addresses[] = { 0xabcfc4, 0xabacb8 };
	constexpr Tables original{
		{-0.39269909f, -0.39269909f, -0.39269909f, -0.39269909f, -0.39269909f},
		{0.52359879f, 0.61086524f, 0.69813168f, 0.78539819f, 0.78539819f}
	};
	using UpdatePosition = bool(__thiscall*)(cSC4CameraControl*, uint32_t);
	const auto updatePosition = reinterpret_cast<UpdatePosition>(0x7ccf80);

	// The game's tile width helper multiplies by sin(abs(yaw)) + cos(yaw).
	// At +/-135 degrees the projection collapses. Only this helper needs
	// stock yaw. Keep the live heading for terrain picking and rendering.
	// Both indexed loads are on one page in 1.1.641.
	constexpr uintptr_t scaleLoads[] = {0x7f8304, 0x7f8311};
	bool ScaleUses(uintptr_t table)
	{
		for (auto address : scaleLoads) {
			const auto code = reinterpret_cast<const unsigned char*>(address);
			if (code[0] != 0xd9 || code[1] != 0x04 || code[2] != 0x8d ||
				std::memcmp(code + 3, &table, sizeof table) != 0) return false;
		}
		return true;
	}

	bool SetFixedScale(bool fixed)
	{
		const uintptr_t table = addresses[fixed ? 1 : 0];
		// Avoid rewriting the same operands every frame. If another plugin
		// changed either instruction, do not overwrite its changes.
		if (ScaleUses(table)) return true;
		if (!ScaleUses(addresses[fixed ? 0 : 1])) return false;
		auto begin = reinterpret_cast<void*>(scaleLoads[0]);
		constexpr size_t length = scaleLoads[1] + 7 - scaleLoads[0];
		DWORD old, unused;
		if (!VirtualProtect(begin, length, PAGE_EXECUTE_READWRITE, &old)) return false;
		for (auto address : scaleLoads)
			std::memcpy(reinterpret_cast<void*>(address + 3), &table, sizeof table);
		bool restored = VirtualProtect(begin, length, old, &unused) != 0;
		return FlushInstructionCache(GetCurrentProcess(), begin, length) && restored;
	}

	bool WriteTables(const Tables& tables)
	{
		// The two read-only data blocks are on separate pages. Acquire both
		// before writing either. Keep the second yaw array at its stock values.
		DWORD old[2]{};
		int count = 0;
		for (auto address : addresses) {
			if (!VirtualProtect(reinterpret_cast<void*>(address), sizeof(Tables), PAGE_READWRITE, &old[count])) break;
			++count;
		}
		bool ok = count == 2;
		if (ok) {
			std::memcpy(reinterpret_cast<void*>(addresses[0]), &tables, sizeof tables);
			std::memcpy(reinterpret_cast<void*>(addresses[1] + offsetof(Tables, pitch)), tables.pitch, sizeof tables.pitch);
		}
		while (count > 0) {
			--count;
			DWORD unused;
			if (!VirtualProtect(reinterpret_cast<void*>(addresses[count]), sizeof(Tables), old[count], &unused)) ok = false;
		}
		return ok;
	}

	float Radians(float degrees)
	{
		// Keep away from singular projections at cardinal angles.
		float offset = std::remainder(degrees, 90.0f);
		if (std::abs(offset) < 0.001f) degrees += (degrees == 90 ? -0.001f : 0.001f) - offset;
		return degrees * (std::numbers::pi_v<float> / 180.0f);
	}
}

bool CameraView::Compatible()
{
	if (reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)) != 0x400000) return false;
	for (auto address : addresses) {
		if (std::memcmp(reinterpret_cast<const void*>(address), &original, sizeof original) != 0) return false;
	}
	return ScaleUses(addresses[0]);
}

CameraView::CameraView()
{
	cISC4AppPtr app;
	auto main = app ? app->GetMainWindow() : nullptr;
	// Resolve the SC4 application window, then query the map child for
	// cISC4View3DWin. GetChildAs returns a reference released below.
	auto parent = main ? main->GetChildWindowFromID(0x6104489a) : nullptr;
	if (parent) parent->GetChildAs(0x9a47b417, 0xfa47b3f9, reinterpret_cast<void**>(&view));
}

CameraView::~CameraView()
{
	if (view) view->Release();
}

bool CameraView::Modal() const
{
	auto win = view ? view->AsIGZWin() : nullptr;
	auto mgr = win ? win->GetWindowManager() : nullptr;
	return !mgr || mgr->IsModal();
}

bool CameraView::HitTest(int x, int y) const
{
	auto win = view ? view->AsIGZWin() : nullptr;
	auto mgr = win ? win->GetWindowManager() : nullptr;
	if (!mgr || mgr->IsModal()) return false;
	auto hit = mgr->GetWindowFromPoint(x, y);
	// The Steam build delivers map input through a direct child of the
	// 3D view. Exclude unrelated UI even if terrain lies behind it.
	return hit == win || (hit && hit->GetParentWin() == win);
}

size_t CameraView::Zoom() const
{
	auto renderer = view ? view->GetRenderer() : nullptr;
	auto camera = renderer ? renderer->GetCameraControl() : nullptr;
	return camera ? camera->zoom : 0;
}

bool CameraView::RestoreTables()
{
	const bool restored = WriteTables(original);
	return SetFixedScale(false) && restored;
}

std::optional<Point3> CameraView::Center() const
{
	auto renderer = view ? view->GetRenderer() : nullptr;
	uint32_t width = 0, height = 0;
	float point[3]{};
	if (!renderer || !renderer->GetViewportSize(width, height) || !width || !height ||
		!view->PickTerrain(width / 2, height / 2, point, false)) return {};
	for (float value : point) if (!std::isfinite(value)) return {};
	return Point3{point[0], point[1], point[2]};
}

bool CameraView::Apply(const Angles& angles, const std::optional<Point3>& pivot) const
{
	auto renderer = view ? view->GetRenderer() : nullptr;
	auto camera = renderer ? renderer->GetCameraControl() : nullptr;
	if (!camera) return false;
	// Restore the exact stock float bits on reset. Recomputing them
	// from degrees can differ by a rounding step.
	Tables t = original;
	const Angles defaults;
	for (size_t i = 0; i < angles.pitch.size(); ++i) {
		if (angles.yaw != defaults.yaw) t.yaw[i] = -Radians(angles.yaw);
		if (angles.pitch[i] != defaults.pitch[i]) t.pitch[i] = Radians(angles.pitch[i]);
	}
	if (!SetFixedScale(angles.yaw != defaults.yaw) || !WriteTables(t)) return false;
	camera->yaw = t.yaw[0];
	const auto zoom = std::min(camera->zoom, 4u);
	if (pivot) {
		// Keep the same point in world space, even at a different tilt.
		camera->target = OrbitTarget(*pivot, camera->target.y, camera->orientation, camera->yaw, t.pitch[zoom]);
	}
	const Point3 desired = camera->target;
	// Mode 2 refreshes the viewport and notifies the game of an angle change.
	// It can also move the target to enforce the vanilla scroll limits.
	if (!updatePosition(camera, 2)) return false;
	if (pivot && (std::abs(desired.x - camera->target.x) > 0.01f || std::abs(desired.z - camera->target.z) > 0.01f)) {
		// Mode 0 applies the position without another full angle change,
		// which would run the same scroll constraint a second time.
		camera->target = desired;
		if (!updatePosition(camera, 0)) return false;
	}
	renderer->ForceFullRedraw();
	if (Logger::GetInstance().IsEnabled(LogLevel::Debug)) {
		Logger::GetInstance().WriteLineFormatted(LogLevel::Debug, "Scale %.6f", camera->worldUnitsPerPixel);
		if (!pivot) return true;
		if (auto actual = Center()) {
			Logger::GetInstance().WriteLineFormatted(LogLevel::Debug, "Center shift X %.2f Y %.2f Z %.2f",
				actual->x - pivot->x, actual->y - pivot->y, actual->z - pivot->z);
		}
	}
	return true;
}
