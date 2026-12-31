#pragma once

// London's additions to vanilla form lists, from Data/F4SE/Plugins/B21_LondonImmigration/FormLists/<plugin>.json,
// which the conversion writes.
// In memory only, so they are applied every session; vanilla entries are never removed. Call at kGameDataReady.
namespace b21li::formlists
{
    void Apply();
}
