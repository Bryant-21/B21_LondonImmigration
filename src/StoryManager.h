#pragma once

// While the player is in a world or interior LondonWorldSpace.esm defines, the Story Manager skips quests from
// Fallout 4, its DLC and Creation Club (radiant quests and random encounters among them); anywhere else it skips London's.
// Call at kGameDataReady.
namespace b21li::storymanager
{
    void Install();
    // Kingsley Baxter's quest starts at 5000 caps found, which Fallout 4 counts too, and his package runs to the player in any
    // world. Call once, at kGameDataReady.
    void KeepTaxCollectorInLondon();
    // B21_LI_Native.NeverStart: a run-once quest that never ran can no longer be started, not even by setting a stage of it; AllowStart undoes that.
    bool Bind(RE::BSScript::IVirtualMachine* a_vm);
}
