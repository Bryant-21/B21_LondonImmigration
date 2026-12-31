#include "pch.h"

#include "StoryManager.h"

#include "GameIDs.h"
#include "Place.h"
#include "Rules.h"

#include "fusionframework/FormLookup.h"
#include "fusionframework/Hooks.h"

#include <memory>

namespace b21li::storymanager
{
    namespace
    {
        constexpr std::uint32_t kNextQuest = 2;

        std::uint32_t (*originalVisitQuest)(RE::BGSStoryManagerTreeVisitor*, RE::TESQuest&) = nullptr;

        std::uint32_t VisitQuest(RE::BGSStoryManagerTreeVisitor* a_finder, RE::TESQuest& a_quest)
        {
            const auto* file = a_quest.GetFile(0);
            if (!file || !rules::SkipsQuest(file->GetFilename(), place::PlayerInLondon())) return originalVisitQuest(a_finder, a_quest);
            // What the original does last on every path, so this query does not visit the quest again.
            a_quest.lastVisitorID = a_finder->queryID;
            return kNextQuest;
        }

        // The save's change flag of alreadyRun, as TESQuest::StartUp sets it.
        constexpr std::uint32_t kAlreadyRunChange = 0x4000000;

        void SetAlreadyRun(RE::TESQuest* a_quest, bool a_alreadyRun)
        {
            if (!a_quest || a_quest->alreadyRun == a_alreadyRun) return;
            a_quest->alreadyRun = a_alreadyRun;
            a_quest->AddChange(kAlreadyRunChange);
        }

        void NeverStart(std::monostate, RE::TESQuest* a_quest) { SetAlreadyRun(a_quest, true); }
        void AllowStart(std::monostate, RE::TESQuest* a_quest) { SetAlreadyRun(a_quest, false); }
    }

    void KeepTaxCollectorInLondon()
    {
        using fusionframework::forms::LookupForm;
        auto* approach = LookupForm<RE::TESPackage>(0x337BF9, rules::kLondonPlugin);
        auto* london = LookupForm<RE::TESWorldSpace>(0x00E701, rules::kLondonPlugin);
        auto* swanAndMitre = LookupForm<RE::TESQuest>(0x1C76B4, rules::kLondonPlugin);
        auto* playerCheck = approach ? approach->packConditions.head : nullptr;
        while (playerCheck && *playerCheck->data.functionData.function != RE::SCRIPT_OUTPUT::kScript_IsInInterior) playerCheck = playerCheck->next;
        if (!playerCheck || !london || !swanAndMitre) {
            REX::WARN("Kingsley Baxter's approach was not found; he may ask for taxes outside London");
            return;
        }
        const auto require = [&](RE::SCRIPT_OUTPUT a_function, RE::TESForm* a_form) {
            // The package frees its conditions through the engine's heap.
            auto* memory = RE::malloc<RE::TESConditionItem>();
            if (!memory) return;
            // A copy, because that check already runs on the player.
            auto* item = std::construct_at(memory, *playerCheck);
            item->data.value = 1.0F;
            item->data.functionData.function = a_function;
            item->data.functionData.param[0] = a_form;
            item->data.functionData.param[1] = nullptr;
            item->next = approach->packConditions.head;
            approach->packConditions.head = item;
        };
        require(RE::SCRIPT_OUTPUT::kScript_GetInWorldspace, london);
        // Stage 0 of Swan & Mitre: every way out of London's opening starts it, so he does not walk into the train crash scenes.
        require(RE::SCRIPT_OUTPUT::kScript_GetStageDone, swanAndMitre);
        REX::INFO("Kingsley Baxter asks for taxes in London only");
    }

    bool Bind(RE::BSScript::IVirtualMachine* a_vm)
    {
        a_vm->BindNativeMethod("B21_LI_Native", "NeverStart", NeverStart);
        a_vm->BindNativeMethod("B21_LI_Native", "AllowStart", AllowStart);
        return true;
    }

    void Install()
    {
        if (fusionframework::hooks::Install({ ids::StoryManagerVisitQuest, reinterpret_cast<void*>(&VisitQuest), reinterpret_cast<void**>(&originalVisitQuest) },
                "London story manager"))
            REX::INFO("Story Manager quests start in their own world: Fallout 4's outside London, London's inside");
    }
}
