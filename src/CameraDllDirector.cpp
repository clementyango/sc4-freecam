// Portions of this file have been adapted from the nam-dll project:
/*
 * Copyright (c) 2023 NAM Team contributors
 *
 * nam-dll is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation, either version 3 of
 * the License, or (at your option) any later version.
 *
 * nam-dll is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with nam-dll.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "Logger.h"
#include "SC4VersionDetection.h"
#include "version.h"
#include "cIGZCOM.h"
#include "cRZCOMDllDirector.h"
#include "cIGZMessage2.h"
#include "cIGZMessage2Standard.h"
#include "cRZMessage2COMDirector.h"
#include "cIGZMessageServer2.h"
#include "GZServPtrs.h"
#include "cIGZCheatCodeManager.h"
#include "cISC4App.h"
#include "CameraInput.h"
#include "CameraView.h"
#include <Windows.h>
#include "wil/resource.h"
#include "wil/win32_helpers.h"
#include <vector>
#include <string>
#include "StringViewUtil.h"
#include <cmath>

// Game notification IDs inherited from memo33. They identify events, not
// executable addresses. Subscribe once per app and bind controls per city.
static constexpr uint32_t kMessageCheatIssued = 0x230E27AC;
static constexpr uint32_t kSC4MessagePostCityInit = 0x26D31EC1;
static constexpr uint32_t kSC4MessagePreCityShutdown = 0x26D31EC2;

// Preserve upstream's command and director identities. Running both DLLs
// would give the game two owners of the same commands and camera state.
static constexpr uint32_t kPitchAngleCheatID = 0x4A3A1EF5;
static constexpr uint32_t kYawAngleCheatID = 0x6E88F96F;
static constexpr uint32_t kCameraDllDirectorID = 0x23B41621;

static constexpr int numZooms = 5;

namespace
{
	std::filesystem::path GetDllFolderPath()
	{
		wil::unique_cotaskmem_string modulePath = wil::GetModuleFileNameW(wil::GetModuleInstanceHandle());

		std::filesystem::path temp(modulePath.get());

		return temp.parent_path();
	}
}

// The game owns the framework and window. This director owns the input
// subscription and registers the optional console commands for each city.
class CameraDllDirector final : public cRZMessage2COMDirector
{
public:

	CameraDllDirector()
	{
		std::filesystem::path dllFolderPath = GetDllFolderPath();

		config = Configuration::Load(dllFolderPath / "SC4FreeCam.ini");
		Logger& logger = Logger::GetInstance();
		logger.Init(dllFolderPath / "SC4FreeCam.log", config.logging ? LogLevel::Debug : LogLevel::Error);
		logger.WriteLogFileHeader("SC4 FreeCam " PLUGIN_VERSION_STR);
	}

	uint32_t GetDirectorID() const override
	{
		return kCameraDllDirectorID;
	}

	void PostCityInit()
	{
		input.Start(GetActiveWindow(), config);
		if (!config.console) return;
		Logger& logger = Logger::GetInstance();
		cISC4AppPtr pSC4App;
		if (pSC4App)
		{
			cIGZCheatCodeManager* pCheatMgr = pSC4App->GetCheatCodeManager();
			if (pCheatMgr)
			{
				pCheatMgr->AddNotification2(this, 0);
				pCheatMgr->RegisterCheatCode(kPitchAngleCheatID, cRZBaseString("CameraPitch"));
				pCheatMgr->RegisterCheatCode(kYawAngleCheatID, cRZBaseString("CameraYaw"));
			}
			else
			{
				logger.WriteLine(LogLevel::Error, "The cheat manager pointer was null.");
			}
		}
	}

	void PreCityShutdown()
	{
		input.Stop();
		if (!config.console) return;
		cISC4AppPtr pSC4App;
		if (pSC4App)
		{
			cIGZCheatCodeManager* pCheatMgr = pSC4App->GetCheatCodeManager();
			if (pCheatMgr)
			{
				pCheatMgr->UnregisterCheatCode(kPitchAngleCheatID);
				pCheatMgr->UnregisterCheatCode(kYawAngleCheatID);
				pCheatMgr->RemoveNotification2(this, 0);
			}
		}
	}

	void ShowUsage()
	{
		Logger& logger = Logger::GetInstance();
		logger.WriteLine(LogLevel::Info, "Usage:\n  CameraYaw [angle] (defaults to 22.5)\n  CameraPitch [angle1] [angle2] .. [angle5] (defaults to previous zoom's pitch angle or game default)");
	}

	// Token zero is the command name. An empty argument list resets that
	// axis. Reject the entire request if any token has an invalid suffix
	// or would introduce NaN or infinity into the camera transform.
	bool ParseCheatString(const std::string_view& cheatString, std::vector<float_t>* values, size_t maxCount)
	{
		std::vector<std::string_view> arguments;
		arguments.reserve(maxCount + 1);
		StringViewUtil::Split(cheatString, ' ', arguments);

		if (arguments.size() >= 1 && arguments.size() <= maxCount + 1) {
			for (size_t i = 1; i < arguments.size(); i++) {
				char* end = nullptr;
				float_t arg = std::strtof(arguments[i].data(), &end);
				if (!std::isfinite(arg) || end != arguments[i].data() + arguments[i].size()) {
					ShowUsage();
					return false;
				} else {
					values->push_back(arg);
				}
			}
			return true;
		} else {
			ShowUsage();
			return false;
		}
	}

	void ProcessCheat(cIGZMessage2Standard* message)
	{
		const auto id = static_cast<uint32_t>(message->GetData1());
		if (!config.console || (id != kPitchAngleCheatID && id != kYawAngleCheatID)) return;
		auto str = static_cast<cIGZString*>(message->GetVoid2());
		std::vector<float> values;
		if (!str || !ParseCheatString(str->ToChar(), &values, id == kYawAngleCheatID ? 1 : numZooms)) return;

		// Start from the displayed angles so changing one axis preserves the
		// other. SetAngles also stops any unfinished mouse movement.
		Angles angles = input.Current();
		if (id == kYawAngleCheatID) {
			angles.yaw = values.empty() ? Angles{}.yaw : std::remainder(values.front(), 360.0f);
		} else if (values.empty()) {
			angles.pitch = Angles{}.pitch;
		} else {
			for (size_t i = 0; i < angles.pitch.size(); ++i)
				angles.pitch[i] = std::clamp(values[std::min(i, values.size() - 1)], 1.0f, 89.999f);
		}
		input.SetAngles(angles);
	}

	bool PreAppShutdown() override
	{
		input.Stop();
		return cRZCOMDllDirector::PreAppShutdown();
	}

	bool DoMessage(cIGZMessage2* pMsg) override
	{
		cIGZMessage2Standard* pStandardMessage = static_cast<cIGZMessage2Standard*>(pMsg);
		uint32_t msgType = pStandardMessage->GetType();

		switch (msgType)
		{
		case kSC4MessagePostCityInit:
			PostCityInit();
			break;
		case kMessageCheatIssued:
			ProcessCheat(pStandardMessage);
			break;
		case kSC4MessagePreCityShutdown:
			PreCityShutdown();
			break;
		}

		return true;
	}

	bool PostAppInit() override
	{
		Logger& logger = Logger::GetInstance();
		cIGZMessageServer2Ptr pMsgServ;
		if (pMsgServ)
		{
			std::vector<uint32_t> requiredNotifications;
			requiredNotifications.push_back(kSC4MessagePostCityInit);
			requiredNotifications.push_back(kMessageCheatIssued);
			requiredNotifications.push_back(kSC4MessagePreCityShutdown);

			for (uint32_t messageID : requiredNotifications)
			{
				if (!pMsgServ->AddNotification(this, messageID))
				{
					logger.WriteLine(LogLevel::Error, "Failed to subscribe to the required notifications.");
					return false;
				}
			}
		}
		else
		{
			logger.WriteLine(LogLevel::Error, "Failed to subscribe to the required notifications.");
			return false;
		}

		return true;
	}

	bool OnStart(cIGZCOM*) override
	{
		const uint16_t gameVersion = versionDetection.GetGameVersion();
		// Check the version first. Compatible reads build-specific addresses,
		// which need not be mapped in any other release.
		if (gameVersion == 641 && CameraView::Compatible())
		{
			cIGZFrameWork* const pFramework = RZGetFrameWork();
			if (pFramework->GetState() < cIGZFrameWork::kStatePreAppInit) {
				pFramework->AddHook(this);
			} else {
				PreAppInit();
			}
		}
		else
		{
			Logger& logger = Logger::GetInstance();
			logger.WriteLineFormatted(
				LogLevel::Error,
				"Requires build 641 and unmodified camera tables. Detected build %d.",
				gameVersion);
		}
		return true;
	}

private:

	const SC4VersionDetection versionDetection;
	Configuration config;
	CameraInput input;
};

cRZCOMDllDirector* RZGetCOMDllDirector() {
	static CameraDllDirector sDirector;
	return &sDirector;
}