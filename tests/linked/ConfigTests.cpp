#include <catch2/catch_test_macros.hpp>

#include "Config.h"

// The mod's config as it ships: data/config/FloatingDamageVR.toml, embedded in this executable as in the mod's DLL.

TEST_CASE("Config: the shipped config loads")
{
    floating_damage::Config config;

    // the embedded default alone, with no file in the user's Documents read or written
    REQUIRE_NOTHROW(config.loadEmbeddedDefaultOnly());
}
