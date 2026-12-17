#pragma once

#include "numbers/DamageRecord.h"

namespace floating_damage
{
    /**
     * Losses of health the framework handed over since the session loaded, for the devbench state.
     */
    struct LossCounts
    {
        // those of no Hit, queued as Ticks, and a Hit's own, which its record shows already
        int ticks = 0;
        int ofHits = 0;
    };

    bool startCapture();
    void takeRecords(std::vector<DamageRecord>& out);
    LossCounts lossCounts();
    void resetLossCounts();
}
