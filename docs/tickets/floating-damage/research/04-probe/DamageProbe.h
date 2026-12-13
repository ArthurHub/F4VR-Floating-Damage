#pragma once

// THROWAWAY PROBE for the wayfinder ticket "How are damage-over-time ticks caught?". Delete once it is resolved.
namespace floating_damage::probe
{
    void install();
    void onGameLoaded();
    void onFrameUpdate();
}
