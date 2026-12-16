#include "NumberPool.h"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "numbers/HitAggregation.h"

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
    }

    /**
     * The right and up axes of the plane facing the viewer at a point, as a billboard there lies (right horizontal, up
     * toward the world's up). Looking straight up or down leaves no horizontal right, so the world's X axis stands in.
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

    /**
     * A spawn point moved fLiftCm toward the HMD, so a number at the hit does not clip into the Target.
     */
    Vec3 liftedPoint(const Vec3& point, const Vec3& hmd, const PoolSettings& settings)
    {
        return point + (hmd - point).normalized() * (settings.liftCm * look::UNITS_PER_CM);
    }

    /**
     * A following number's offset from the point it follows now: its offset, or while it slides to it (fAccumulatedMoveTime),
     * the way there from where it was, eased out (1 - (1 - t)^2). The zero vector for a number that does not follow.
     */
    Vec3 followOffset(const DamageNumber& number, const PoolSettings& settings)
    {
        if (!number.follow) {
            return {};
        }
        const auto& follow = *number.follow;
        if (follow.slideAt < 0.0f || settings.moveTime <= 0.0f) {
            return follow.offset;
        }
        const float t = std::clamp((number.age - follow.slideAt) / settings.moveTime, 0.0f, 1.0f);
        const float eased = 1.0f - (1.0f - t) * (1.0f - t);
        return follow.fromOffset + (follow.offset - follow.fromOffset) * eased;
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
     * A number's opacity now: its life fade (a total's from the last Hit added to it), times its eviction fade once evicted, which reaches 0 fEvictionFade seconds
     * after the eviction (at once when that is 0).
     */
    float numberAlpha(const DamageNumber& number, const PoolSettings& settings)
    {
        auto alpha = lifeAlpha(number.shownFor(), settings.lifetime);
        if (number.evicted()) {
            const float since = number.age - number.evictedAt;
            alpha *= settings.evictionFade > 0.0f ? std::clamp(1.0f - since / settings.evictionFade, 0.0f, 1.0f) : 0.0f;
        }
        return alpha;
    }

    /**
     * A number's size factor now: a total's BUMP_SCALE as a Hit adds to it, back to 1 linearly over BUMP_TIME; 1 for a
     * number that only spawned.
     */
    float numberBump(const DamageNumber& number)
    {
        if (number.hits <= 1) {
            return 1.0f;
        }
        const float left = 1.0f - std::clamp(number.shownFor() / look::BUMP_TIME, 0.0f, 1.0f);
        return 1.0f + (look::BUMP_SCALE - 1.0f) * left;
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
        DamageNumber number{ .serial = _nextSerial++, .content = request.content, .follow = request.follow };

        number.origin = liftedPoint(request.position, request.hmd, settings);

        Vec3 right, up;
        viewBasis(number.origin, request.hmd, right, up);
        std::uniform_real_distribution<float> angles(look::DRIFT_DIRECTION_MIN_DEG, look::DRIFT_DIRECTION_MAX_DEG);
        const float angle = toRadians(angles(_random));
        number.driftDirection = right * std::cos(angle) + up * std::sin(angle);
        number.driftDistance = (number.origin - request.hmd).length() * std::tan(toRadians(look::DRIFT_ANGLE_DEG));

        while (liveCount(request.content.target) >= (std::max)(1, settings.maxPerTarget)) {
            evictOldest(true, request.content.target);
        }
        while (liveCount() >= (std::max)(1, settings.maxTotal)) {
            evictOldest(false, 0);
        }

        _numbers.push_back(number);
        return number;
    }

    /**
     * Adds a Hit to its Target's running total, if one shows (not evicted; advance() drops one past its lifetime): the exact damage and
     * Blocked Damage sum, the value is the sum rounded as a Hit's, the Hit's crit, sneak, body part and damage type replace
     * the total's, and the fade starts over; its drift carries on. A following total whose Hit landed (sAnchor hit) more
     * than fAccumulatedMoveCm from where the total is now moves to the impact, and follows from there: at once, or sliding
     * over fAccumulatedMoveTime from where it is. None without a total, and the Hit is not added.
     */
    std::optional<DamageNumber> NumberPool::addToTotal(const NumberContent& hit, const PoolSettings& settings, const std::optional<Relocation>& landed)
    {
        const auto total = std::ranges::find_if(_numbers, [&](const DamageNumber& number) {
            return number.content.total && !number.evicted() && number.content.target == hit.target;
        });
        if (total == _numbers.end()) {
            return std::nullopt;
        }
        auto& content = total->content;
        content.amount += hit.amount;
        content.value = shownValue(content.amount);
        content.blocked += hit.blocked;
        content.crit = hit.crit;
        content.sneak = hit.sneak;
        content.bodyPart = hit.bodyPart;
        content.damageType = hit.damageType;
        total->refreshedAt = total->age;
        ++total->hits;
        if (landed && total->follow) {
            auto& follow = *total->follow;
            const auto offsetNow = followOffset(*total, settings);
            if ((landed->position - (landed->reference + offsetNow)).length() > settings.moveDistanceCm * look::UNITS_PER_CM) {
                follow.offset = landed->position - landed->reference;
                if (settings.moveTime > 0.0f) {
                    follow.fromOffset = offsetNow;
                    follow.slideAt = total->age;
                } else {
                    follow.slideAt = -1.0f;
                    total->origin = liftedPoint(landed->position, landed->hmd, settings);
                }
            }
        }
        return *total;
    }

    /**
     * Moves each following number with its Target: its origin is the point it follows now plus its offset, lifted toward
     * the HMD where it is now. One whose point is none (its Target gone or without 3D) stays where it was.
     */
    void NumberPool::follow(const FollowPoint& reference, const Vec3& hmd, const PoolSettings& settings)
    {
        for (auto& number : _numbers) {
            if (!number.follow) {
                continue;
            }
            if (const auto point = reference(*number.follow)) {
                number.origin = liftedPoint(*point + followOffset(number, settings), hmd, settings);
            }
        }
    }

    /**
     * Ages every number by a frame's game time, and drops those past their lifetime (a total's counted from the last Hit
     * added to it) or done with their eviction fade.
     */
    void NumberPool::advance(const float deltaSeconds, const PoolSettings& settings)
    {
        const float delta = (std::max)(deltaSeconds, 0.0f);
        for (auto& number : _numbers) {
            number.age += delta;
        }
        std::erase_if(_numbers, [&](const DamageNumber& number) {
            return number.shownFor() >= settings.lifetime || (number.evicted() && number.age - number.evictedAt >= settings.evictionFade);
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
            return !number.evicted() && number.content.target == target;
        }));
    }

    /**
     * Starts the eviction fade of the oldest live number, of one Target or of any.
     */
    void NumberPool::evictOldest(const bool sameTarget, const TargetKey target)
    {
        const auto oldest = std::ranges::find_if(_numbers, [&](const DamageNumber& number) {
            return !number.evicted() && (!sameTarget || number.content.target == target);
        });
        if (oldest != _numbers.end()) {
            oldest->evictedAt = oldest->age;
        }
    }
}
