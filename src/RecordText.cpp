#include "pch.h"

#include "RecordText.h"

#include "fusionframework/FormLookup.h"
#include "fusionframework/Translations.h"

namespace b21li::recordtext
{
    namespace
    {
        constexpr auto kPlugin = "B21_LondonImmigration.esp";
        using fusionframework::translations::Text;

        void NameMarker(RE::TESFormID id, const std::string& name)
        {
            auto* ref = fusionframework::forms::LookupForm<RE::TESObjectREFR>(id, kPlugin);
            auto* marker = ref && ref->extraList ? ref->extraList->GetByType<RE::ExtraMapMarker>() : nullptr;
            if (marker && marker->mapMarkerData) marker->mapMarkerData->fullName = name;
        }
    }

    void Apply()
    {
        fusionframework::translations::Load("B21_LondonImmigrationUI");
        if (auto* door = fusionframework::forms::LookupForm<RE::TESObjectDOOR>(0x801, kPlugin)) door->fullName = Text("Vertibird");
        NameMarker(0x803, Text("Vertibird"));
        // Only an English name is replaced: the game's own, in its language, is already right.
        auto* commonwealth = fusionframework::forms::LookupForm<RE::TESWorldSpace>(0x3C, "Fallout4.esm");
        if (commonwealth && std::string_view{commonwealth->fullName.c_str()} == "Commonwealth") commonwealth->fullName = Text("Commonwealth");
    }
}
