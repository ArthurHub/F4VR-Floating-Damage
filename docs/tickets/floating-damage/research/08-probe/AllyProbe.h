#pragma once

// THROWAWAY PROBE for the wayfinder ticket "How does v1 tell an ally Source?"
// (docs/tickets/floating-damage/issues/08-ally-sources.md). Not v1 code.
namespace floating_damage::probe
{
    void install();
    void onGameLoaded();
    void onFrameUpdate();
}
