#pragma once

// Whether the player is in a world or interior LondonWorldSpace.esm defines, and what changes there: failed skill checks
// stay failed, and the money is London's tickets. Everything goes back to Fallout 4's when the player leaves.
namespace b21li::place
{
    // Call at kGameDataReady. False when London is not loaded.
    bool Install();
    bool PlayerInLondon();
}
