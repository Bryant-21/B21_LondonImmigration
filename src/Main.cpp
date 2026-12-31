#include "pch.h"

#include "CharacterStart.h"
#include "FormLists.h"
#include "LondonUi.h"
#include "Place.h"
#include "RandomReplies.h"
#include "RecordText.h"
#include "StoryManager.h"
#include "Traits.h"

#include "fusionframework/AlternateStart.h"
#include "fusionframework/Require.h"

namespace
{
    constexpr auto kName = "B21_LondonImmigration";

    void OnMessage(F4SE::MessagingInterface::Message* a_message)
    {
        if (!a_message || a_message->type != F4SE::MessagingInterface::kGameDataReady || !a_message->data) return;
        if (b21li::place::Install()) {
            b21li::storymanager::Install();
            b21li::storymanager::KeepTaxCollectorInLondon();
            b21li::randomreplies::Install();
        } else REX::WARN("LondonWorldSpace.esm is not loaded");
        b21li::londonui::RegisterHud();
        b21li::formlists::Apply();
        b21li::recordtext::Apply();
    }
}

extern "C" F4SE::PluginVersionData F4SEPlugin_Version;

// Old-gen (1.10.163) loader path; NG/AE F4SE read the version data instead. Mirrors Tales.
F4SE_EXPORT bool F4SEAPI F4SEPlugin_Query(const F4SE::QueryInterface* a_f4se, F4SE::PluginInfo* a_info)
{
    if (!a_f4se || !a_info || a_f4se->IsEditor()) return false;
    if (a_f4se->RuntimeVersion() != F4SE::RUNTIME_1_10_163) return false;
    a_info->infoVersion = F4SE::PluginInfo::kVersion;
    a_info->name = kName;
    a_info->version = F4SEPlugin_Version.pluginVersion;
    return true;
}

F4SE_PLUGIN_LOAD(const F4SE::LoadInterface* a_f4se)
{
    F4SE::Init(a_f4se, {.log = false});
    fusionframework::log::Init(kName);
    REX::INFO("{} loaded (runtime {:08X})", kName, a_f4se->RuntimeVersion().pack());
    if (!fusionframework::require::Check("London Immigration", {fusionframework::require::kFramework}).empty()) return true;
    fusionframework::alternatestart::Register("folon.london", "Fallout: London");
    // Overture plays London's own intro (shipped as Video/FOLON/Intro.bk2), so Fallout 4's is skipped.
    fusionframework::alternatestart::ReplaceIntro("folon.london", "");
    b21li::londonui::Install();
    b21li::traits::Install();
    const auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(b21li::londonui::Bind) || !papyrus->Register(b21li::traits::Bind) ||
        !papyrus->Register(b21li::storymanager::Bind) || !papyrus->Register(b21li::characterstart::Bind))
        REX::ERROR("Papyrus registration failed; London's countdowns, search areas, trait menu and start are off");
    const auto* messaging = F4SE::GetMessagingInterface();
    if (!messaging || !messaging->RegisterListener(OnMessage)) REX::ERROR("RegisterListener failed; London's Story Manager gate and form lists are off");
    return true;
}
