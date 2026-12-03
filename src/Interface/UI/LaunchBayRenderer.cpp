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
    constexpr int PLANET_SIZE = 384;
    Texture2D planet{};
    Shader planetShader{};
    int rotationLocation = -1;

    float Ease(float value) {
        const float t = std::clamp(value, 0.0f, 1.0f);
        return t * t * (3 - 2 * t);
    }

    Vector2 ReleaseShake(float progress, float strength) {
        constexpr float shakeDuration = 0.22f;
        const float elapsed = (progress - LaunchTiming::RELEASE_PROGRESS) * LaunchTiming::DURATION_SECONDS;
        const float phase = std::clamp(elapsed / shakeDuration, 0.0f, 1.0f);
        const float falloff = strength * (1 - phase) * (1 - phase);
        return {3.4f * falloff * std::sin(phase * 16), 2.3f * falloff * std::sin(phase * 21)};
    }

    Vector2 PlanetCenter(Rectangle viewport) {
        return {viewport.x + viewport.width * 0.71f, viewport.y + viewport.height * 0.40f};
    }

    Color PlanetPixel(float x, float y) {
        const float radiusSquared = x * x + y * y;
        if (radiusSquared >= 1) {
            return BLANK;
        }

        const float z = std::sqrt(1 - radiusSquared);
        const float warp = std::sin(x * 7 + z * 4) * 0.7f + std::sin(y * 5 - x * 3);
        const float land = std::sin(y * 9 + z * 5 + warp) + std::cos(x * 12 - y * 4 + warp);
        const float dust = std::sin(y * 29 + warp * 2 + x * 3) * 0.07f +
                           std::sin(x * 47 + z * 31) * std::cos(y * 54 + warp * 3) * 0.025f;
        const float sunlight = std::clamp(-0.50f * x - 0.35f * y + 0.65f * z, 0.0f, 1.0f);
        Color surface = ColorLerp({109, 134, 131, 255}, {186, 146, 109, 255},
                                  std::clamp(0.5f + 0.31f * land + dust, 0.0f, 1.0f));
        surface = ColorLerp({9, 21, 27, 255}, surface, 0.13f + 0.87f * sunlight);
        const float atmosphere = (1 - z) * (1 - z) * (0.19f + sunlight * 0.7f);
        surface = ColorLerp(surface, {184, 212, 197, 255}, atmosphere);
        return Fade(surface, std::min(1.0f, (1 - radiusSquared) * 108.0f));
    }

    void DrawSpace(Rectangle view, Vector2 destination) {
        DrawRectangleGradientV(static_cast<int>(view.x) - 4, static_cast<int>(view.y) - 4,
                               static_cast<int>(view.width) + 8, static_cast<int>(view.height) + 8,
                               {19, 35, 36, 255}, SPACE);
        std::uint32_t seed = 307;
        for (int i = 0; i < 94; ++i) {
            seed = 1664525U * seed + 1013904223U;
            const float x = static_cast<float>(seed >> 16) / 65536 * view.width;
            seed = 1664525U * seed + 1013904223U;
            const float y = static_cast<float>(seed >> 16) / 65536 * view.height;
            DrawCircleV({view.x + x, view.y + y}, i % 9 == 0 ? 1.15f : 0.6f,
                        Fade(RAYWHITE, i % 9 == 0 ? 0.70f : 0.39f));
        }

        const float radius = view.height * 0.42f;
        DrawCircleGradient(destination, radius + 24, {114, 158, 149, 105}, BLANK);
        constexpr Rectangle source{0, 0, PLANET_SIZE, PLANET_SIZE};
        const Rectangle disc{destination.x - radius, destination.y - radius, 2 * radius, 2 * radius};
        if (rotationLocation >= 0) {
            const float rotation = static_cast<float>(std::fmod(GetTime() * 0.095, 2.0 * PI));
            SetShaderValue(planetShader, rotationLocation, &rotation, SHADER_UNIFORM_FLOAT);
            BeginShaderMode(planetShader);
            DrawTexturePro(planet, source, disc, {}, 0, WHITE);
            EndShaderMode();
        } else {
            DrawTexturePro(planet, source, disc, {}, 0, WHITE);
        }
    }

    void DrawCradle(Vector2 center, float opening) {
        DrawRectangleRounded({center.x - 120, center.y + 29, 240, 46}, 0.18f, 4, {15, 23, 26, 255});
        DrawLineEx({center.x - 113, center.y + 29}, {center.x + 113, center.y + 29}, 2, RAIL);
        DrawPoly(center, 8, 84, 22.5f, {40, 51, 53, 255});
        DrawPolyLinesEx(center, 8, 83, 22.5f, 2, RAIL);
        DrawCircleV(center, 58, SPACE);
        DrawRing(center, 57, 66, 0, 360, 44, STEEL);
        DrawRingLines(center, 57, 66, 0, 360, 44, RAIL);
        DrawRing(center, 60, 63, 201, 236, 12, AMBER);
        DrawRing(center, 60, 63, 22, 57, 12, AMBER);

        for (int side : {-1, 1}) {
            const float y = center.y + static_cast<float>(side) * (39 + 13 * opening);
            DrawRectanglePro({center.x, y, 76, 11}, {38, 5.5f}, -34, RAIL);
            DrawRectanglePro({center.x - 2, y + 3, 64, 6}, {32, 3}, -34, STEEL);
            DrawCircleV({center.x + 29, y - 18}, 2.2f, AMBER);
        }
    }

    void DrawHatch(Vector2 center, float opening) {
        const Rectangle rim{center.x - 96, center.y - 32, 192, 62};
        DrawRectangleRounded(rim, 0.2f, 6, RAIL);
        DrawRectangleRounded({rim.x + 4, rim.y + 4, rim.width - 8, rim.height - 8}, 0.2f, 6, SPACE);
        const float panelWidth = 89 - 68 * opening;
        const Rectangle left{center.x - 92, center.y - 26, panelWidth, 50};
        const Rectangle right{center.x + 92 - panelWidth, center.y - 26, panelWidth, 50};
        DrawRectangleRec(left, STEEL);
        DrawRectangleRec(right, STEEL);
        DrawLineEx({left.x + left.width, left.y + 4}, {left.x + left.width, left.y + 45}, 2, AMBER);
        DrawLineEx({right.x, right.y + 4}, {right.x, right.y + 45}, 2, AMBER);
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
        planetShader = LoadShader(nullptr, ASSETS_DIR "shaders/planet.fs");
        if (IsShaderValid(planetShader)) {
            rotationLocation = GetShaderLocation(planetShader, "rotation");
        }
    }

    void DrawExterior(Rectangle viewport, float progress, float shakeStrength) {
        const Vector2 shake = ReleaseShake(progress, shakeStrength);
        viewport.x += shake.x;
        viewport.y += shake.y;
        DrawSpace(viewport, PlanetCenter(viewport));
    }

    void DrawLauncher(Rectangle viewport, BodyColor color, float progress, float shakeStrength) {
        const float opening = Ease(progress / 0.23f);
        const float sinceRelease = progress - LaunchTiming::RELEASE_PROGRESS;
        const float flight = Ease(sinceRelease / 0.69f);
        const Vector2 cradle{viewport.x + 178, viewport.y + viewport.height + 62};
        const Vector2 destination = PlanetCenter(viewport);
        const Vector2 shake = ReleaseShake(progress, shakeStrength);
        DrawHatch({cradle.x + 24, viewport.y + viewport.height - 13}, opening);
        DrawCradle(cradle, opening);
        const Vector2 capsule{
            cradle.x + (destination.x - cradle.x + shake.x) * flight,
            cradle.y + (destination.y - cradle.y + shake.y) * flight + 24 * flight * (1 - flight)
        };
        const float thrust = Ease(sinceRelease / 0.09f) * (1 - Ease((progress - 0.67f) / 0.19f));
        DrawCapsule(capsule, color, 0.74f - 0.70f * flight, thrust);
    }

    void Close() {
        if (IsShaderValid(planetShader)) {
            UnloadShader(planetShader);
        }
        UnloadTexture(planet);
    }

} // namespace Interface::UI::LaunchBayRenderer
