#include "NumberPool.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace floating_damage
{
    namespace
    {
        // below this a vector has no direction to normalize to
        constexpr float TINY_LENGTH = 1e-4f;

        constexpr float toRadians(const float degrees)
        {
            return degrees * std::numbers::pi_v<float> / 180.0f;
        }

        /**
         * The right and up axes of the plane facing the viewer at a point, as a billboard there lies. Looking straight up
         * or down leaves no horizontal right, so the world's X axis stands in.
         */
        void viewBasis(const Vec3& at, const Vec3& viewer, Vec3& right, Vec3& up)
        {
            auto forward = (at - viewer).normalized();
            if (forward.length() < TINY_LENGTH) {
                forward = { 0.0f, 1.0f, 0.0f };
            }
            right = forward.cross({ 0.0f, 0.0f, 1.0f });
            right = right.length() < TINY_LENGTH ? Vec3{ 1.0f, 0.0f, 0.0f } : right.normalized();
            up = right.cross(forward);
        }
    }

    float Vec3::length() const
    {
        return std::sqrt(dot(*this));
    }

    /**
     * The unit vector of the same direction, or the zero vector for one too short to have a direction.
     */
    Vec3 Vec3::normalized() const
    {
        const float len = length();
        return len < TINY_LENGTH ? Vec3{} : *this * (1.0f / len);
    }

    /**
     * A number's size, its capital height per unit of distance in look::CAPITAL_HEIGHT_PER_DISTANCE: 2 x fTextScale, grown
     * by fSizeGrowth per tenfold damage, x fCritSizeBoost for a crit, capped at fMaxSize x fTextScale. No floor: the number
     * is oriented text, which keeps shrinking where the framework's billboard would stop at size 1.
     */
    float numberSize(const int value, const bool crit, const PoolSettings& settings)
    {
        auto size = look::BASE_SIZE * settings.textScale * (1.0f + settings.sizeGrowth * std::log10(static_cast<float>((std::max)(1, value))));
        if (crit) {
            size *= settings.critSizeBoost;
        }
        return (std::min)(size, settings.maxSize * settings.textScale);
    }

    /**
     * The share of its drift a number has covered at an age: 1 - (1 - t / 8.96 s)^2.5, held at 1 after the travel time.
     */
    float driftEasing(const float age)
    {
        const float t = std::clamp(age / look::TRAVEL_TIME, 0.0f, 1.0f);
        return 1.0f - std::pow(1.0f - t, look::EASE_POWER);
    }

    /**
     * A number's opacity from its age alone: 1 until 56% of the lifetime, then linearly down to 0 at its end.
     */
    float lifeAlpha(const float age, const float lifetime)
    {
        const float fadeStart = lifetime * look::FADE_START_SHARE;
        if (age <= fadeStart) {
            return 1.0f;
        }
        const float fadeLength = (std::max)(lifetime - fadeStart, 1e-3f);
        return std::clamp(1.0f - (age - fadeStart) / fadeLength, 0.0f, 1.0f);
    }

    /**
     * A number's opacity now: its life fade, times its eviction fade once evicted, which reaches 0 fEvictionFade seconds
     * after the eviction (at once when that is 0).
     */
    float numberAlpha(const DamageNumber& number, const PoolSettings& settings)
    {
        auto alpha = lifeAlpha(number.age, settings.lifetime);
        if (number.evicted()) {
            const float since = number.age - number.evictedAt;
            alpha *= settings.evictionFade > 0.0f ? std::clamp(1.0f - since / settings.evictionFade, 0.0f, 1.0f) : 0.0f;
        }
        return alpha;
    }

    /**
     * Where a number is now: its origin, moved along its drift direction by the eased share of its drift distance,
     * times fDriftScale as the config has it now.
     */
    Vec3 numberPosition(const DamageNumber& number, const PoolSettings& settings)
    {
        return number.origin + number.driftDirection * (number.driftDistance * settings.driftScale * driftEasing(number.age));
    }

    NumberPool::NumberPool(const std::uint32_t seed)
        : _random(seed)
    {}

    /**
     * Starts a Damage Number: lifts its spawn point toward the HMD, picks its drift direction at random in the lower half
     * of the plane facing the HMD, and sizes the drift to 1.6 degrees of view from there. Before adding it, the oldest
     * live numbers over iMaxPerTarget (of its Target) and iMaxTotal start their eviction fade and stop counting.
     */
    DamageNumber NumberPool::spawn(const SpawnRequest& request, const PoolSettings& settings)
    {
        DamageNumber number{ .serial = _nextSerial++,
            .value = request.value,
            .crit = request.crit,
            .sneak = request.sneak,
            .target = request.target,
            .blocked = request.blocked,
            .bodyPart = request.bodyPart,
            .damageType = request.damageType,
            .tick = request.tick };

        number.origin = request.position + (request.hmd - request.position).normalized() * (settings.liftCm * look::UNITS_PER_CM);

        Vec3 right, up;
        viewBasis(number.origin, request.hmd, right, up);
        std::uniform_real_distribution<float> angles(look::DRIFT_DIRECTION_MIN_DEG, look::DRIFT_DIRECTION_MAX_DEG);
        const float angle = toRadians(angles(_random));
        number.driftDirection = right * std::cos(angle) + up * std::sin(angle);
        number.driftDistance = (number.origin - request.hmd).length() * std::tan(toRadians(look::DRIFT_ANGLE_DEG));

        while (liveCount(request.target) >= (std::max)(1, settings.maxPerTarget)) {
            evictOldest(true, request.target);
        }
        while (liveCount() >= (std::max)(1, settings.maxTotal)) {
            evictOldest(false, 0);
        }

        _numbers.push_back(number);
        return number;
    }

    /**
     * Ages every number by a frame's game time, and drops those past their lifetime or done with their eviction fade.
     */
    void NumberPool::advance(const float deltaSeconds, const PoolSettings& settings)
    {
        const float delta = (std::max)(deltaSeconds, 0.0f);
        for (auto& number : _numbers) {
            number.age += delta;
        }
        std::erase_if(_numbers, [&](const DamageNumber& number) {
            return number.age >= settings.lifetime || (number.evicted() && number.age - number.evictedAt >= settings.evictionFade);
        });
    }

    void NumberPool::clear()
    {
        _numbers.clear();
    }

    /**
     * The numbers that count toward the limits: every one not evicted.
     */
    int NumberPool::liveCount() const
    {
        return static_cast<int>(std::ranges::count_if(_numbers, [](const DamageNumber& number) {
            return !number.evicted();
        }));
    }

    int NumberPool::liveCount(const TargetKey target) const
    {
        return static_cast<int>(std::ranges::count_if(_numbers, [&](const DamageNumber& number) {
            return !number.evicted() && number.target == target;
        }));
    }

    /**
     * Starts the eviction fade of the oldest live number, of one Target or of any.
     */
    void NumberPool::evictOldest(const bool sameTarget, const TargetKey target)
    {
        const auto oldest = std::ranges::find_if(_numbers, [&](const DamageNumber& number) {
            return !number.evicted() && (!sameTarget || number.target == target);
        });
        if (oldest != _numbers.end()) {
            oldest->evictedAt = oldest->age;
        }
    }
}
