#pragma once

// Address Library IDs missing from upstream commonlibf4, as {OG 1.10.163, NG, AE}. Re-check with `modkit re` before
// adding more.
namespace b21li::ids
{
    // BGSStoryManagerTreeVisitor::VisitControl BGSStoryManagerQuestFinder::VisitQuest(TESQuest&):
    // 1.10.163 0x7F3270 (exact match); AE 1.11.240 0x7FB810, same body. Returns 0 (quest
    // started), 1 (retry) or 2 (next quest), and on every path ends with quest+0x20 = finder+0x38.
    inline constexpr REL::ID StoryManagerVisitQuest{ 528546, 2214156, 2214156 };
}
