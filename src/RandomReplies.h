#pragma once

// London leaves many runs of random replies without a Random End. Its own Extended Dialogue Interface does not need one; the
// public 1.4.x gives no reply at all, so "Barter" opens nothing and "I need to go" never ends the talk.
// Call once, at kGameDataReady.
namespace b21li::randomreplies
{
    void Install();
}
