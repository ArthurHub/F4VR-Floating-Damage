#pragma once

#include <optional>

#include "render/ScopeLens.h"

namespace floating_damage
{
    bool isScoped();
    std::optional<ScopeView> scopeView();
}
