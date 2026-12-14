#include "GameClock.h"

// The game's clock on Fallout 4 VR 1.2.72, checked in the binary and the game (ticket 10):
// - RE::BSTimer (ID 1256126, VR 0x145BBC040, in every installed VR address library) has the flat layout: the ~550
//   rip-relative accesses to it hit the same fields in the same proportions as flat 1.10.163's. Its `delta` follows
//   slowed time (sgtm 0.5 halves it, against `realTimeDelta`) but keeps running while the pause menu is open.
// - RE::UI::menuMode (+0x1E0) is 1 while the pause menu is open and 0 after: the count of menus pausing the game.
namespace floating_damage
{
    /**
     * Whether a menu has stopped the game's time, as the pause menu does.
     */
    bool isGamePaused()
    {
        const auto ui = RE::UI::GetSingleton();
        return ui && ui->menuMode > 0;
    }

    /**
     * This frame's game time in seconds: the frame's delta under slowed time, and 0 while a menu pauses the game.
     */
    float gameFrameDelta()
    {
        const auto timer = RE::BSTimer::GetSingleton();
        if (!timer || isGamePaused()) {
            return 0.0f;
        }
        return (std::max)(timer->delta, 0.0f);
    }
}
