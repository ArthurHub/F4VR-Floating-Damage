#pragma once

#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "numbers/DamageType.h"

// The live Damage Numbers: spawn, the limits and eviction, age, fade, size and drift. Plain std, so it is unit tested in
// tests/numbers/; the renderer (src/render/NumberRenderer) draws what it holds, and the mod feeds it SpawnRequests.
namespace floating_damage
{
    /**
     * A point or direction in game units, the game's axes (Z up), kept apart from RE::NiPoint3 so this file stays plain std.
     */
    struct Vec3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        Vec3 operator+(const Vec3& other) const
        {
            return { x + other.x, y + other.y, z + other.z };
        }

        Vec3 operator-(const Vec3& other) const
        {
            return { x - other.x, y - other.y, z - other.z };
        }

        Vec3 operator*(const float scale) const
        {
            return { x * scale, y * scale, z * scale };
        }

        float dot(const Vec3& other) const
        {
            return x * other.x + y * other.y + z * other.z;
        }

        Vec3 cross(const Vec3& other) const
        {
            return { y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x };
        }

        float length() const;
        Vec3 normalized() const;
    };

    // the look and motion constants the spec keeps in code ("Constants in code")
    namespace look
    {
        // the drift direction's range in the plane facing the HMD: 0 right, 90 up, so the lower half
        constexpr float DRIFT_DIRECTION_MIN_DEG = 190.0f;
        constexpr float DRIFT_DIRECTION_MAX_DEG = 350.0f;
        // the drift covers this angle of view, seen from the HMD at spawn, in TRAVEL_TIME, eased out by EASE_POWER
        constexpr float DRIFT_ANGLE_DEG = 1.6f;
        constexpr float TRAVEL_TIME = 8.96f;
        constexpr float EASE_POWER = 2.5f;
        // the fade starts at this share of the lifetime and reaches 0 at its end
        constexpr float FADE_START_SHARE = 0.56f;
        // the size of a 1-damage number at fTextScale 1
        constexpr float BASE_SIZE = 2.0f;
        // game units in a cm: 70 a meter
        constexpr float UNITS_PER_CM = 0.7f;
    }

    /**
     * The config values the pool reads, copied from the config each frame, so a change applies to live numbers too.
     */
    struct PoolSettings
    {
        // seconds
        float lifetime = 1.6f;
        float driftScale = 1.5f;
        // seconds an evicted number takes to fade out; 0 removes it at once
        float evictionFade = 0.15f;
        // cm the spawn point moves toward the HMD
        float liftCm = 11.0f;
        float textScale = 0.6f;
        // the effective growth per tenfold damage: 0 while bSizeByDamage is off
        float sizeGrowth = 0.15f;
        float critSizeBoost = 1.15f;
        // the size cap, before textScale
        float maxSize = 2.2f;
        int maxPerTarget = 15;
        int maxTotal = 50;
    };

    // which Target a number belongs to, for the per-Target limit: the caller's key, such as the Target's form ID
    using TargetKey = std::uint64_t;

    /**
     * What a Damage Number shows, and the Target it belongs to: set when it spawns, never changed.
     */
    struct NumberContent
    {
        // the whole number shown
        int value = 0;
        bool crit = false;
        bool sneak = false;
        TargetKey target = 0;
        // Blocked Damage before rounding, and the body part Tag's text (side dropped, in capitals), empty for none; whether
        // they show is the config's call at draw time
        float blocked = 0.0f;
        std::string bodyPart;
        // a Hit's damage type, colored with bColorByDamageType; none for a Tick's number
        std::optional<DamageType> damageType;
        // a Tick stream's number, colored cDamageOverTime
        bool tick = false;
    };

    /**
     * What a new Damage Number is made from: what it shows, and where.
     */
    struct SpawnRequest
    {
        NumberContent content;
        // the spawn point in the world, before the lift toward the HMD
        Vec3 position;
        // the HMD's position at spawn: the drift's plane and distance are taken from it
        Vec3 hmd;
    };

    /**
     * One live Damage Number. It is fixed in the world from its spawn on; only its age changes.
     */
    struct DamageNumber
    {
        // spawn order, counted from 1 since the pool was made
        std::uint32_t serial = 0;
        NumberContent content;
        // the spawn point after the lift
        Vec3 origin;
        // unit drift direction, in the plane that faced the HMD at spawn
        Vec3 driftDirection;
        // world distance of the whole drift at fDriftScale 1
        float driftDistance = 0.0f;
        // seconds of game time since spawn
        float age = 0.0f;
        // the age its eviction fade started at; negative while it is not evicted
        float evictedAt = -1.0f;

        bool evicted() const
        {
            return evictedAt >= 0.0f;
        }
    };

    void viewBasis(const Vec3& at, const Vec3& viewer, Vec3& right, Vec3& up);
    float numberSize(int value, bool crit, const PoolSettings& settings);
    float driftEasing(float age);
    float lifeAlpha(float age, float lifetime);
    float numberAlpha(const DamageNumber& number, const PoolSettings& settings);
    Vec3 numberPosition(const DamageNumber& number, const PoolSettings& settings);

    /**
     * The live Damage Numbers, oldest first. The game thread spawns, advances and draws them.
     */
    class NumberPool
    {
    public:
        explicit NumberPool(std::uint32_t seed = std::random_device{}());

        DamageNumber spawn(const SpawnRequest& request, const PoolSettings& settings);
        void advance(float deltaSeconds, const PoolSettings& settings);
        void clear();

        const std::vector<DamageNumber>& numbers() const
        {
            return _numbers;
        }

        int liveCount() const;
        int liveCount(TargetKey target) const;

    private:
        void evictOldest(bool sameTarget, TargetKey target);

        std::vector<DamageNumber> _numbers;
        std::mt19937 _random;
        std::uint32_t _nextSerial = 1;
    };
}
