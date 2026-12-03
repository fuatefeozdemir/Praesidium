#include "../../../include/Interface/World/PlayerRenderer.h"
#include "../../../include/Engine/Config/WorldConfig.h"

#include "raylib.h"

namespace {

    constexpr float PLAYER_RADIUS = 12.0f;

    Vector2 ToVector2(const Data::CoreData::Vector2Int& position) {
        return {
            static_cast<float>(position.x),
            static_cast<float>(position.y)
        };
    }

} // namespace

namespace Interface::World::PlayerRenderer {

    void Draw(const Data::EntityData::Player& player) {
        // TODO: Replace basic shape with sprite or animation rendering.
        DrawCircleV(ToVector2(player.position), PLAYER_RADIUS, BLUE);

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
