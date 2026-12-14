#include "Scope.h"

// The vanilla scope view on Fallout 4 VR 1.2.72, checked in the game: bringing a scoped weapon's eyepiece to the HMD
// opens the ScopeMenu, blacks out the view and shows the scope camera's zoomed render on the lens widget; lowering it
// closes the menu. Scopes Framework keeps that menu (it reskins ScopeMenu.swf). A scope that never opens it, as True
// Scopes, which renders its own lens, reads as not scoped.
namespace floating_damage
{
    /**
     * Whether the player looks through a scope: the game's ScopeMenu is open. Game thread.
     */
    bool isScoped()
    {
        static const RE::BSFixedString scopeMenu{ "ScopeMenu" };
        const auto ui = RE::UI::GetSingleton();
        return ui && ui->GetMenuOpen(scopeMenu);
    }
}
