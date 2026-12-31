#include "pch.h"

#include "RandomReplies.h"

#include "Rules.h"

#include "fusionframework/FormLookup.h"

namespace b21li::randomreplies
{
    namespace
    {
        using Action = RE::BGSSceneActionPlayerDialogue;
        constexpr std::size_t kStartAction = 0x12;

        void (*originalStartAction)(Action*, RE::BGSScene*) = nullptr;
        const RE::BGSKeyword* londonTalk = nullptr;

        // On every start: the game loads a quest's lines each time the quest starts.
        void StartAction(Action* a_action, RE::BGSScene* a_scene)
        {
            if (a_scene && a_scene->HasKeyword(londonTalk)) {
                for (std::size_t slot = 0; slot < std::size(a_action->pNPCResponseTopics); ++slot) {
                    const auto* choices = a_action->responseTopics[slot];
                    const auto* replies = a_action->pNPCResponseTopics[slot];
                    if (!choices || !replies) continue;
                    rules::ForEachRandomEnd(
                        replies->numTopicInfos,
                        [&](std::size_t a_index) {
                            const auto* choice = a_index < choices->numTopicInfos ? choices->topicInfos[a_index] : nullptr;
                            return choice && (choice->responses.head || choice->dataInfo);
                        },
                        [&](std::size_t a_index) { return replies->topicInfos[a_index] && replies->topicInfos[a_index]->IsRandom(); },
                        [&](std::size_t a_index) { replies->topicInfos[a_index]->data.flags.set(RE::TOPIC_INFO_DATA::TOPIC_INFO_FLAGS::kRandomEnd); });
                }
            }
            originalStartAction(a_action, a_scene);
        }
    }

    void Install()
    {
        londonTalk = fusionframework::forms::LookupForm<RE::BGSKeyword>(0x19FDA6, rules::kLondonPlugin);
        if (!londonTalk) {
            REX::WARN("London's dialogue keyword was not found; some of its people may not answer");
            return;
        }
        REL::Relocation<std::uintptr_t> table{ RE::VTABLE::BGSSceneActionPlayerDialogue[0] };
        originalStartAction = reinterpret_cast<decltype(originalStartAction)>(table.write_vfunc(kStartAction, &StartAction));
        REX::INFO("London's random replies are always said");
    }
}
