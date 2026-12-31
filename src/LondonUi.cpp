#include "pch.h"

#include "LondonUi.h"

#include "Rules.h"

#include "fusionframework/CoSave.h"
#include "fusionframework/FormLookup.h"
#include "fusionframework/Translations.h"
#include "fusionhud/Provider.h"

#include <map>
#include <mutex>
#include <optional>

namespace b21li::londonui
{
    namespace
    {
        constexpr std::uint32_t kAreasRecord = 'AREA';
        constexpr RE::TESFormID kLondonWorld = 0x00E701;

        struct Area
        {
            std::int32_t id;
            // A worldspace, or an interior cell when `interior` is set.
            RE::TESFormID place;
            std::int32_t interior;
            float x, y, radius;
        };

        // Papyrus writes; the HUD's sample and UI threads read.
        std::mutex lock;
        std::optional<std::int32_t> secondsLeft;
        bool insideArea = false;
        std::map<std::int32_t, Area> areas;

        // The native gets the zone's position only. Its trigger tells the world or interior; London's custom origins are
        // markers in the main world.
        void FindPlace(Area& a_area)
        {
            a_area.place = fusionframework::forms::LookupFormID(kLondonWorld, rules::kLondonPlugin);
            std::array<const RE::TESForm*, 3> triggers{};
            for (std::size_t i = 0; auto id : { 0x2CD184u, 0x2CD188u, 0x2CD189u })
                triggers[i++] = fusionframework::forms::LookupForm(id, rules::kLondonPlugin);
            const auto [forms, formsLock] = RE::TESForm::GetAllForms();
            RE::BSAutoReadLock guard{ formsLock };
            if (!forms) return;
            for (const auto& [id, form] : *forms) {
                const auto* zone = form ? form->As<RE::TESObjectREFR>() : nullptr;
                if (!zone || !zone->GetObjectReference() || !std::ranges::contains(triggers, static_cast<const RE::TESForm*>(zone->GetObjectReference()))) continue;
                const auto* cell = zone->GetParentCell();
                if (!cell || std::abs(zone->GetPositionX() - a_area.x) > 1.0F || std::abs(zone->GetPositionY() - a_area.y) > 1.0F) continue;
                a_area.interior = cell->IsInterior();
                if (a_area.interior) a_area.place = cell->GetFormID();
                else if (cell->worldSpace) a_area.place = cell->worldSpace->GetFormID();
                return;
            }
        }

        bool TimerStart(std::monostate)
        {
            const std::scoped_lock guard(lock);
            if (!secondsLeft) secondsLeft = 0;
            return true;
        }

        bool TimerUpdate(std::monostate, std::int32_t a_seconds)
        {
            const std::scoped_lock guard(lock);
            secondsLeft = a_seconds;
            return true;
        }

        bool TimerStop(std::monostate)
        {
            const std::scoped_lock guard(lock);
            secondsLeft.reset();
            return true;
        }

        bool CompassStart(std::monostate)
        {
            const std::scoped_lock guard(lock);
            return insideArea = true;
        }

        bool CompassStop(std::monostate)
        {
            const std::scoped_lock guard(lock);
            insideArea = false;
            return true;
        }

        bool AddArea(std::monostate, std::int32_t a_id, float a_x, float a_y, float a_radius, RE::TESForm*)
        {
            Area area{ a_id, 0, 0, a_x, a_y, a_radius };
            FindPlace(area);
            const std::scoped_lock guard(lock);
            areas.insert_or_assign(a_id, area);
            return true;
        }

        bool RemoveArea(std::monostate, std::int32_t a_id)
        {
            const std::scoped_lock guard(lock);
            return areas.erase(a_id) != 0;
        }

        void Save(const F4SE::SerializationInterface* a_save)
        {
            const std::scoped_lock guard(lock);
            if (!a_save->OpenRecord(kAreasRecord, 1)) return;
            for (const auto& [id, area] : areas) a_save->WriteRecordData(area);
        }

        bool Load(const F4SE::SerializationInterface* a_save, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
        {
            if (a_type != kAreasRecord || a_version != 1) return false;
            const std::scoped_lock guard(lock);
            for (std::uint32_t read = 0; read + sizeof(Area) <= a_length; read += sizeof(Area)) {
                Area area{};
                if (a_save->ReadRecordData(&area, sizeof(area)) != sizeof(area)) break;
                const auto place = a_save->ResolveFormID(area.place);
                if (!place) continue;
                area.place = *place;
                areas.insert_or_assign(area.id, area);
            }
            return true;
        }

        // London's scripts start a running countdown again after a load, and its zones answer the player's next step.
        void Revert()
        {
            const std::scoped_lock guard(lock);
            secondsLeft.reset();
            insideArea = false;
            areas.clear();
        }

        void Status(void*, FUSIONHUD_Status* a_out)
        {
            const std::scoped_lock guard(lock);
            if (insideArea) fusionhud::Claim(a_out, FUSIONHUD_STATUS_INSIDE_AREA, &FUSIONHUD_Status::insideArea, 1);
        }

        void Tracker(void*, FUSIONHUD_TrackerSink* a_sink)
        {
            std::optional<std::int32_t> left;
            {
                const std::scoped_lock guard(lock);
                left = secondsLeft;
            }
            if (!left) return;
            const auto title = fusionframework::translations::Text("Time left");
            const auto clock = rules::Clock(*left);
            const char* objective = clock.c_str();
            const FUSIONHUD_TrackerRow row{ sizeof(row), title.c_str(), 1, &objective, 0, 0, 1 };
            a_sink->add(a_sink->host, &row);
        }

        void MapAreas(void*, FUSIONHUD_MapAreaSink* a_sink)
        {
            const std::scoped_lock guard(lock);
            for (const auto& [id, area] : areas) {
                const FUSIONHUD_MapArea circle{ sizeof(circle), area.interior ? 0 : area.place, area.interior ? area.place : 0, area.x, area.y, area.radius, 0 };
                a_sink->add(a_sink->host, &circle);
            }
        }
    }

    void Install()
    {
        fusionframework::cosave::Add({ .save = Save, .load = Load, .revert = Revert });
        fusionframework::cosave::Register('B2LI');
    }

    void RegisterHud()
    {
        const auto* host = fusionhud::FindHost();
        if (!host) {
            REX::INFO("Fusion HUD is not installed: London's countdowns and search areas are not drawn");
            return;
        }
        FUSIONHUD_Provider provider{};
        provider.size = sizeof(provider);
        provider.name = "B21_LondonImmigration";
        provider.priority = 100;
        provider.status = Status;
        provider.tracker = Tracker;
        provider.mapAreas = MapAreas;
        if (!host->registerProvider(&provider)) REX::WARN("Fusion HUD refused the London provider");
    }

    bool Bind(RE::BSScript::IVirtualMachine* a_vm)
    {
        a_vm->BindNativeMethod("FOLON:FOLON_UITimer", "Start", TimerStart);
        a_vm->BindNativeMethod("FOLON:FOLON_UITimer", "UpdateValues", TimerUpdate);
        a_vm->BindNativeMethod("FOLON:FOLON_UITimer", "Stop", TimerStop);
        a_vm->BindNativeMethod("FOLON:FOLON_UICompasSZ", "Start", CompassStart);
        a_vm->BindNativeMethod("FOLON:FOLON_UICompasSZ", "Stop", CompassStop);
        a_vm->BindNativeMethod("FOLON:FOLON_UIMapSearchArea", "AddArea", AddArea);
        a_vm->BindNativeMethod("FOLON:FOLON_UIMapSearchArea", "RemoveArea", RemoveArea);
        return true;
    }
}
