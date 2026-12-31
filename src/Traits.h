#pragma once

// The trait choice at the end of London's character creation (PRKF:PRKF OpenTraitsMenuFL).
namespace b21li::traits
{
    // Plugin load.
    void Install();
    bool Bind(RE::BSScript::IVirtualMachine* a_vm);
    // Main thread, every frame: opens the menu a script asked for once the screen is free.
    void OpenPending();
}
