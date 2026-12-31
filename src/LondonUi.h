#pragma once

// The countdown, compass and map area natives London's scripts call (FOLON:FOLON_UITimer, FOLON_UICompasSZ,
// FOLON_UIMapSearchArea), drawn by Fusion HUD.
namespace b21li::londonui
{
    // Plugin load: the natives and the co-save record.
    void Install();
    // kGameDataReady: the Fusion HUD provider.
    void RegisterHud();
    bool Bind(RE::BSScript::IVirtualMachine* a_vm);
}
