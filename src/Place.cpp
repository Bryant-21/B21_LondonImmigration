#include "pch.h"

#include "Place.h"

#include "Rules.h"
#include "Traits.h"

#include "fusionframework/FormLookup.h"
#include "fusionframework/PlayerUpdate.h"
#include "fusionframework/Translations.h"

#include <array>

namespace b21li::place
{
    namespace
    {
        using fusionframework::translations::Text;

        const RE::TESFile* london = nullptr;

        struct Number
        {
            const char* name;
            float inLondon;
            float before = 0.0F;
        };
        // London asks for a skill with a speech check: the failed answer is a Hard one, which these make fail every time.
        std::array numbers{ Number{ "fAVDCharismaBaseEasy", -9900.0F }, Number{ "fAVDCharismaBaseMedium", -9900.0F },
            Number{ "fAVDCharismaBaseHard", -9900.0F }, Number{ "fAVDCharismaMultEasy", 100.0F }, Number{ "fAVDCharismaMultMedium", 100.0F },
            Number{ "fAVDCharismaMultHard", 100.0F }, Number{ "fAVDCharismaMin", 0.0F } };

        struct Words
        {
            const char* name;
            const char* english;
            std::string inLondon;
            const char* before = nullptr;
        };
        std::array words{ Words{ "sInventoryPlayerMoney", "Tickets" }, Words{ "sInventoryPlayerMoneySingularLabel", "ticket" },
            Words{ "sInventoryPlayerMoneySingularList", "Ticket" } };

        // The engine pays with this one form, so London's ticket is its look and name, not a form of its own.
        struct Money
        {
            RE::TESObjectMISC* form = nullptr;
            RE::BGSMaterialSwap* ticketSwap = nullptr;
            std::string name;
            RE::BSFixedString model;
            RE::BGSMaterialSwap* swap = nullptr;
        } money;

        bool applied = false;

        RE::Setting* Find(const char* name)
        {
            auto* settings = RE::GameSettingCollection::GetSingleton();
            return settings ? settings->GetSetting(name) : nullptr;
        }

        void Enter()
        {
            for (auto& number : numbers)
                if (auto* setting = Find(number.name)) {
                    number.before = setting->GetFloat();
                    setting->SetFloat(number.inLondon);
                }
            for (auto& word : words)
                if (auto* setting = Find(word.name)) {
                    word.inLondon = Text(word.english);
                    word.before = setting->GetString().data();
                    setting->SetString(word.inLondon.data());
                }
            if (money.form && money.ticketSwap) {
                money.name = money.form->fullName.c_str();
                money.model = money.form->model;
                money.swap = money.form->swapForm;
                money.form->fullName = Text("Ticket");
                money.form->model = "Props\\GenericKeycard01.nif";
                money.form->swapForm = money.ticketSwap;
            }
        }

        void Leave()
        {
            for (const auto& number : numbers)
                if (auto* setting = Find(number.name)) setting->SetFloat(number.before);
            for (const auto& word : words)
                if (auto* setting = Find(word.name)) setting->SetString(const_cast<char*>(word.before));
            if (money.form && money.ticketSwap) {
                money.form->fullName = money.name;
                money.form->model = money.model;
                money.form->swapForm = money.swap;
            }
        }

        void Update(RE::PlayerCharacter* a_player, float)
        {
            if (a_player && a_player->GetParentCell() && PlayerInLondon() != applied) {
                applied = !applied;
                applied ? Enter() : Leave();
                REX::INFO("the player {} London", applied ? "entered" : "left");
            }
            traits::OpenPending();
        }
    }

    bool PlayerInLondon()
    {
        const auto* player = RE::PlayerCharacter::GetSingleton();
        const auto* cell = player ? player->GetParentCell() : nullptr;
        if (!cell || !london) return false;
        const RE::TESForm* owner = cell->IsExterior() && cell->worldSpace ? static_cast<const RE::TESForm*>(cell->worldSpace) : cell;
        return owner->GetFile(0) == london;
    }

    bool Install()
    {
        london = fusionframework::forms::LoadedFile(rules::kLondonPlugin);
        if (!london) return false;
        money.form = fusionframework::forms::LookupForm<RE::TESObjectMISC>(0x0F, "Fallout4.esm");
        money.ticketSwap = fusionframework::forms::LookupForm<RE::BGSMaterialSwap>(0x30C925, rules::kLondonPlugin);
        fusionframework::player::OnUpdate(0, Update);
        return true;
    }
}
