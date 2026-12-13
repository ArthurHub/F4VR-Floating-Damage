#pragma once

#include "Resources.h"
#include "core/common/CommonUtils.h"
#include "core/config/ConfigBase.h"

namespace floating_damage
{
    /**
     * The mod's config: data/config/FloatingDamageVR.toml, embedded as the default and reloaded live from the user's copy.
     */
    class Config : public ConfigBase
    {
    public:
        Config()
            : ConfigBase(Version::PROJECT, IDR_CONFIG)
        {}

    protected:
        virtual void loadConfigInternal(const toml::table& config) override;
    };

    inline Config g_config;
}
