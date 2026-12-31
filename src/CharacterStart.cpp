#include "pch.h"

#include "CharacterStart.h"

#include <F4SE/API.h>

namespace b21li::characterstart
{
    namespace
    {
        // Only this one: London's other commands stop Fallout 4's own quests, which a shared game still plays.
        constexpr std::string_view kSexChange = "player.sexchange";

        void ExecuteCommand(std::monostate, RE::BSFixedString a_command)
        {
            if (a_command != kSexChange) {
                REX::INFO("London's console command '{}' is left out", a_command.c_str());
                return;
            }
            F4SE::GetTaskInterface()->AddTask([] {
                RE::Console::ExecuteCommand(kSexChange.data());
                REX::INFO("London's character choice: a woman");
            });
        }
    }

    bool Bind(RE::BSScript::IVirtualMachine* a_vm)
    {
        if (!REX::W32::GetModuleHandleW(L"ConsoleUtilF4.dll")) a_vm->BindNativeMethod("ConsoleUtil", "ExecuteCommand", ExecuteCommand);
        return true;
    }
}
