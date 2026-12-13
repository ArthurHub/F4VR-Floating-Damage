#include "Config.h"

namespace
{
    const char* DEFAULT_SECTION = Version::PROJECT.data();
}

namespace floating_damage
{
    void Config::loadConfigInternal(const toml::table& /*config*/)
    {
        // TODO: read the mod's values as config[DEFAULT_SECTION]["key"].value_or(default), the default for a key that is missing or of another type
    }
}
