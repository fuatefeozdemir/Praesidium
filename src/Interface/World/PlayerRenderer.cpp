#include "../../../include/Interface/World/PlayerRenderer.h"
#include "../../../include/Engine/Config/WorldConfig.h"

#include "raylib.h"

namespace {

    Vector2 ToVector2(const Data::CoreData::Vector2Int& position) {
        return {
            static_cast<float>(position.x),
            static_cast<float>(position.y)
        };
    }

} // namespace

namespace Interface::World::PlayerRenderer {

    Color GetBodyColor(Data::EntityData::BodyColor color) {
        using Data::EntityData::BodyColor;
        switch (color) {
            case BodyColor::OCHRE: return {211, 163, 82, 255};
            case BodyColor::STEEL_BLUE: return {108, 159, 188, 255};
            case BodyColor::MOSS: return {132, 163, 118, 255};
            case BodyColor::RUST: return {191, 113, 94, 255};
            case BodyColor::IVORY: return {215, 212, 190, 255};
            case BodyColor::LAVENDER: return {168, 140, 194, 255};
            case BodyColor::TEAL: return {86, 178, 170, 255};
            case BodyColor::GRAPHITE: return {122, 131, 139, 255};
        }
        return WHITE;
    }

    void DrawBody(Vector2 center, float scale, Data::EntityData::BodyColor color) {
        constexpr Color shell{32, 39, 42, 255};
        constexpr Color helmet{64, 75, 79, 255};
        constexpr Color visor{204, 231, 228, 255};
        const Color plate = GetBodyColor(color);
        const Vector2 head{center.x, center.y - 1.3f * scale};

        DrawCircleV({center.x + scale, center.y + 1.8f * scale}, 11.8f * scale, Fade(BLACK, 0.28f));
        DrawCircleV(center, 12.0f * scale, shell);
        DrawCircleV(center, 10.6f * scale, plate);
        DrawRing(center, 8.9f * scale, 10.6f * scale, 20, 160, 20, ColorBrightness(plate, -0.26f));
        DrawRing(center, 9.8f * scale, 10.6f * scale, 205, 335, 20, ColorBrightness(plate, 0.26f));

        DrawCircleV(head, 6.9f * scale, shell);
        DrawCircleV(head, 5.6f * scale, helmet);
        DrawRectangleRounded({head.x - 3.25f * scale, head.y - 2.8f * scale, 6.5f * scale, 2.2f * scale},
                             0.8f, 6, visor);
        DrawRectangleRec({center.x - 1.3f * scale, center.y + 7.1f * scale, 2.6f * scale, 1.1f * scale}, shell);
    }

    void Draw(const Data::EntityData::Player& player) {
        DrawBody(ToVector2(player.position), 1.1f, player.bodyColor);

        if (player.actionTimer > 0) {
            constexpr float tileSize = Engine::Config::TILE_SIZE;
            constexpr float barWidth = tileSize - 8.0f;
            const float x = player.lastTargetX * tileSize + 4.0f;
            const float y = player.lastTargetY * tileSize - 5.0f;
            const float progress = static_cast<float>(player.actionTimer) /
                Data::EntityData::MANUAL_MINING_TICKS;
            DrawRectangleRec({x, y, barWidth, 4.0f}, DARKGRAY);
            DrawRectangleRec({x, y, barWidth * progress, 4.0f}, GOLD);
        }
    }

} // namespace Interface::World::PlayerRenderer
