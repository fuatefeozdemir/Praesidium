#include "../../../include/Interface/World/LandingEffect.h"

#include <algorithm>
#include <cmath>

namespace {

    constexpr int DURATION = 40;
    constexpr Color DUST{164, 149, 124, 255};
    constexpr Color EMBER{255, 184, 102, 255};
    constexpr Color FLASH{255, 233, 187, 255};

    struct Particle {
        float angle;
        float reach;
        float radius;
    };

    constexpr Particle DUST_PUFFS[]{
        {8, 44, 6}, {32, 36, 7}, {68, 53, 5}, {98, 45, 8}, {127, 37, 6}, {151, 49, 7},
        {179, 55, 5}, {209, 43, 6}, {237, 51, 7}, {266, 34, 6}, {302, 47, 7}, {335, 39, 6}
    };
    constexpr Particle SPARKS[]{
        {23, 63, 1.4f}, {84, 48, 1.1f}, {138, 59, 1.3f},
        {194, 52, 1.0f}, {252, 66, 1.5f}, {315, 57, 1.2f}
    };

    Vector2 RadialPoint(Vector2 origin, float angle, float radius) {
        return {origin.x + std::cos(angle * DEG2RAD) * radius,
                origin.y + std::sin(angle * DEG2RAD) * radius};
    }

} // namespace

namespace Interface::World {

    void LandingEffect::Start(Vector2 position) {
        origin = position;
        remainingTicks = DURATION;
    }

    void LandingEffect::Tick() {
        if (remainingTicks > 0) {
            --remainingTicks;
        }
    }

    void LandingEffect::Draw() const {
        if (remainingTicks == 0) {
            return;
        }

        const float time = 1 - static_cast<float>(remainingTicks) / DURATION;
        const float drift = 1 - (1 - time) * (1 - time);
        const float flash = std::max(0.0f, 1 - time * 6);
        const float ring = std::max(0.0f, 1 - time * 2.7f);
        DrawCircleGradient(origin, 24 + 12 * time, Fade(FLASH, 0.8f * flash), BLANK);
        const float rim = 15 + 60 * drift;
        DrawRing(origin, rim, rim + 2, 0, 360, 40, Fade(FLASH, 0.54f * ring));

        for (const auto& puff : DUST_PUFFS) {
            const auto position = RadialPoint(origin, puff.angle, 12 + puff.reach * drift);
            DrawCircleGradient(position, puff.radius * (0.6f + drift),
                               Fade(DUST, 0.55f * (1 - time)), BLANK);
        }

        const float spark = std::max(0.0f, 1 - time * 2.5f);
        for (const auto& ember : SPARKS) {
            const float distance = 16 + ember.reach * drift;
            const auto tip = RadialPoint(origin, ember.angle, distance);
            const auto tail = RadialPoint(origin, ember.angle, distance - 9 * spark);
            DrawLineEx(tail, tip, ember.radius, Fade(EMBER, spark));
        }
    }

} // namespace Interface::World
