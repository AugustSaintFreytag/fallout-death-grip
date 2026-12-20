// xNVSE plugin entry points for Saint's Death Grip.

#include "nvse/nvse_minimal.h"

#include "config/settings.h"
#include "debug/shot_probe.h"
#include "fixes/weapon_node.h"
#include "grip/grips.h"
#include "grip/muzzle_flashes.h"
#include "grip/separation.h"
#include "hooks/drop_hooks.h"
#include "hooks/fire_hooks.h"
#include "utils/log.h"
#include "utils/threads.h"

#include <cstdint>
#include <string>

namespace {

	// Config

	constexpr const char* kPluginName = "SaintsDeathGrip";
	constexpr std::uint32_t kPluginVersion = 1;

	// Messages

	void OnMessage(NVSEMessagingInterface::Message* message) {
		switch (message->type) {
		case NVSEMessagingInterface::kMessage_MainGameLoop:
			sdg::threads::RememberMainThread();
			sdg::grip::UpdateGrips();
			sdg::grip::UpdateSeparations();
			sdg::grip::UpdateMuzzleFlashes();
			sdg::debug::UpdateShotProbe();
			break;
		case NVSEMessagingInterface::kMessage_SaveGame:
			// Force-drop weapons on save to prevent mixed state.
			sdg::grip::ReleaseAllGrips();
			break;
		case NVSEMessagingInterface::kMessage_PreLoadGame:
		case NVSEMessagingInterface::kMessage_ExitToMainMenu:
		case NVSEMessagingInterface::kMessage_NewGame:
			sdg::grip::ClearGrips();
			sdg::grip::ClearSeparations();
			sdg::grip::ClearMuzzleFlashes();
			sdg::debug::ClearShotProbe();
			break;
		default:
			break;
		}
	}

}

extern "C" {

	// Version

	__declspec(dllexport) bool NVSEPlugin_Query(const NVSEInterface* nvse, PluginInfo* info) {
		info->infoVersion = PluginInfo::kInfoVersion;
		info->name = kPluginName;
		info->version = kPluginVersion;

		if (nvse->isEditor) {
			return false;
		}

		return nvse->runtimeVersion == RUNTIME_VERSION_1_4_0_525;
	}

	// Load
	
	__declspec(dllexport) bool NVSEPlugin_Load(NVSEInterface* nvse) {
		sdg::threads::RememberMainThread();

		const PluginHandle pluginHandle = nvse->GetPluginHandle();
		const std::string runtimeDirectory = nvse->GetRuntimeDirectory();

		sdg::log::Open((runtimeDirectory + "SaintsDeathGrip.log").c_str());
		SDG_LOG("Loading %s v%u (xNVSE %08X, runtime %08X).", kPluginName, kPluginVersion, nvse->nvseVersion, nvse->runtimeVersion);

		auto* messaging = static_cast<NVSEMessagingInterface*>(nvse->QueryInterface(kInterface_Messaging));

		if (!messaging || messaging->version < 4 || !messaging->RegisterListener(pluginHandle, "NVSE", OnMessage)) {
			SDG_LOG("Error: Messaging interface is unavailable or defunct.");
			return false;
		}

		sdg::config::Load(runtimeDirectory + "Data\\NVSE\\Plugins\\SaintsDeathGrip.ini");
		sdg::config::LoadFamine(runtimeDirectory + "Data\\config\\Famine.ini");

		// A failed hook is logged and the rest of the plugin still loads.
		if (!sdg::fixes::InstallWeaponNodeFix()) {
			SDG_LOG("Error: Could not install the weapon node fix. Some actors keep their weapon on death.");
		}

		if (!sdg::config::Get().grip.enabled) {
			SDG_LOG("Grip disabled by [Grip] bEnabled=0.");
			return true;
		}

		if (!sdg::hooks::InstallDropHooks()) {
			SDG_LOG("Error: Could not install all death drop hooks.");
		}

		if (!sdg::hooks::InstallFireHooks()) {
			SDG_LOG("Error: Could not install the projectile spawn hook. Gripped guns fire with the engine's aim.");
		}

		SDG_LOG("Plugin loaded.");

		return true;
	}

}
