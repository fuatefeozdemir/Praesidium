#include "../../../include/Interface/UI/LaunchBayRenderer.h"
#include "../../../include/Data/UIData/LaunchTiming.h"
#include "../../../include/Interface/World/PlayerRenderer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

    using Data::EntityData::BodyColor;
    namespace Body = Interface::World::PlayerRenderer;
    namespace LaunchTiming = Data::UIData::LaunchTiming;

    constexpr Color SPACE{12, 19, 24, 255};
    constexpr Color STEEL{37, 47, 50, 255};
    constexpr Color RAIL{83, 97, 98, 255};
    constexpr Color AMBER{230, 170, 100, 255};
    constexpr int PLANET_SIZE = 256;
    Texture2D planet{};

    float Ease(float value) {
        const float t = std::clamp(value, 0.0f, 1.0f);
        return t * t * (3 - 2 * t);
    }

    Vector2 ReleaseShake(float progress) {
        constexpr float shakeDuration = 0.22f;
        const float elapsed = (progress - LaunchTiming::RELEASE_PROGRESS) * LaunchTiming::DURATION_SECONDS;
        const float phase = std::clamp(elapsed / shakeDuration, 0.0f, 1.0f);
        const float falloff = (1 - phase) * (1 - phase);
        return {3.4f * falloff * std::sin(phase * 16), 2.3f * falloff * std::sin(phase * 21)};
    }

    Color PlanetPixel(float x, float y) {
        const float radiusSquared = x * x + y * y;
        if (radiusSquared >= 1) {
            return BLANK;
        }

        const float z = std::sqrt(1 - radiusSquared);
        const float warp = std::sin(x * 7 + z * 4) * 0.7f + std::sin(y * 5 - x * 3);
        const float land = std::sin(y * 9 + z * 5 + warp) + std::cos(x * 12 - y * 4 + warp);
        const float dust = std::sin(y * 29 + warp * 2 + x * 3) * 0.06f;
        const float sunlight = std::clamp(-0.50f * x - 0.35f * y + 0.65f * z, 0.0f, 1.0f);
        Color surface = ColorLerp({109, 134, 131, 255}, {186, 146, 109, 255},
                                  std::clamp(0.5f + 0.31f * land + dust, 0.0f, 1.0f));
        surface = ColorLerp({9, 21, 27, 255}, surface, 0.13f + 0.87f * sunlight);
        const float atmosphere = (1 - z) * (1 - z) * (0.14f + sunlight * 0.6f);
        surface = ColorLerp(surface, {184, 212, 197, 255}, atmosphere);
        return Fade(surface, std::min(1.0f, (1 - radiusSquared) * 108.0f));
    }

    void DrawSpace(Rectangle view, Vector2 destination) {
        DrawRectangleGradientV(static_cast<int>(view.x) - 4, static_cast<int>(view.y) - 4,
                               static_cast<int>(view.width) + 8, static_cast<int>(view.height) + 8,
                               {19, 35, 36, 255}, SPACE);
        std::uint32_t seed = 307;
        for (int i = 0; i < 68; ++i) {
            seed = 1664525U * seed + 1013904223U;
            const float x = static_cast<float>((seed >> 16) % 457);
            seed = 1664525U * seed + 1013904223U;
            const float y = static_cast<float>((seed >> 16) % 353);
            DrawCircleV({view.x + x, view.y + y}, i % 9 == 0 ? 1.15f : 0.6f,
                        Fade(RAYWHITE, i % 9 == 0 ? 0.70f : 0.39f));
        }

        DrawCircleGradient(destination, 140, {114, 158, 149, 105}, BLANK);
        constexpr Rectangle source{0, 0, PLANET_SIZE, PLANET_SIZE};
        DrawTexturePro(planet, source, {destination.x - 113, destination.y - 113, 226, 226},
                       {}, 0, WHITE);
    }

    void DrawCradle(Vector2 center, float opening, float departure) {
        const float retreat = 55 * departure;
        center = {center.x - retreat, center.y + retreat * 0.7f};
        DrawPoly(center, 8, 128, 22.5f, {18, 25, 28, 255});
        DrawPolyLinesEx(center, 8, 127, 22.5f, 2, STEEL);
        DrawCircleV(center, 77, SPACE);
        DrawRing(center, 76, 88, 0, 360, 44, STEEL);
        DrawRingLines(center, 76, 88, 0, 360, 44, RAIL);
        DrawRing(center, 81, 85, 201, 236, 12, AMBER);
        DrawRing(center, 81, 85, 22, 57, 12, AMBER);

        for (int side : {-1, 1}) {
            const float y = center.y + static_cast<float>(side) * (57 + 23 * opening);
            DrawRectanglePro({center.x, y, 110, 14}, {55, 7}, -34, RAIL);
            DrawRectanglePro({center.x - 2, y + 4, 90, 7}, {45, 3.5f}, -34, STEEL);
            DrawCircleV({center.x + 39, y - 24}, 2.2f, AMBER);
        }
    }

    void DrawCapsule(Vector2 position, BodyColor color, float scale, float thrust) {
        if (thrust > 0) {
            const Vector2 tail{position.x - 47 * scale, position.y + 31 * scale};
            const float trail = scale * (32 + 35 * thrust);
            DrawTriangle({tail.x - trail, tail.y + trail * 0.65f}, {tail.x + 6 * scale, tail.y + 13 * scale},
                         {tail.x - 8 * scale, tail.y - 8 * scale}, Fade(AMBER, thrust * 0.72f));
            DrawCircleV(tail, 9 * scale, Fade({245, 211, 150, 255}, thrust));
        }
        DrawPoly(position, 8, 60 * scale, 22.5f, {17, 25, 27, 255});
        DrawPoly(position, 8, 56 * scale, 22.5f, RAIL);
        DrawRing(position, 45 * scale, 48 * scale, 197, 329, 22, {147, 160, 153, 255});
        Body::DrawBody(position, 3.65f * scale, color);
    }

} // namespace

namespace Interface::UI::LaunchBayRenderer {

    void Initialize() {
        Image image = GenImageColor(PLANET_SIZE, PLANET_SIZE, BLANK);
        auto* pixels = static_cast<Color*>(image.data);
        for (int y = 0; y < PLANET_SIZE; ++y) {
            for (int x = 0; x < PLANET_SIZE; ++x) {
                pixels[y * PLANET_SIZE + x] = PlanetPixel((2.0f * x + 1) / PLANET_SIZE - 1,
                                                         (2.0f * y + 1) / PLANET_SIZE - 1);
            }
        }
        planet = LoadTextureFromImage(image);
        UnloadImage(image);
        SetTextureFilter(planet, TEXTURE_FILTER_BILINEAR);
    }

    void Draw(Rectangle viewport, BodyColor color, float progress) {
        const float opening = Ease(progress / 0.23f);
        const float sinceRelease = progress - LaunchTiming::RELEASE_PROGRESS;
        const float flight = Ease(sinceRelease / 0.69f);
        const Vector2 shake = ReleaseShake(progress);
        viewport.x += shake.x;
        viewport.y += shake.y;
        const Vector2 cradle{viewport.x + 139, viewport.y + 237};
        const Vector2 destination{viewport.x + 314, viewport.y + 117};
        DrawSpace(viewport, destination);
        DrawCradle(cradle, opening, flight);
        const Vector2 capsule{
            cradle.x + (destination.x - cradle.x) * flight,
            cradle.y + (destination.y - cradle.y) * flight + 24 * flight * (1 - flight)
        };
        const float thrust = Ease(sinceRelease / 0.09f) * (1 - Ease((progress - 0.67f) / 0.19f));
        DrawCapsule(capsule, color, 1 - 0.96f * flight, thrust);
    }

    void Close() {
        UnloadTexture(planet);
    }

} // namespace Interface::UI::LaunchBayRenderer
