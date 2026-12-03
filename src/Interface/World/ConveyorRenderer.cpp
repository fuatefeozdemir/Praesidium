#include "../../../include/Interface/World/ConveyorRenderer.h"

#include <cmath>

#include "raylib.h"
#include "raymath.h"

#include "../../../include/Engine/Config/WorldConfig.h"
#include "../../../include/Systems/MapSystem.h"

namespace {

    using namespace Data::WorldData;

    constexpr float BELT_PADDING = 4.0f;
    constexpr float ITEM_RADIUS = 6.0f;
    constexpr int BUILD_RANGE = 3;

    Vector2 GetEdgePosition(const Building& building, Direction direction) {
        const float tileSize = static_cast<float>(Engine::Config::TILE_SIZE);
        const float originX = building.position.x * tileSize;
        const float originY = building.position.y * tileSize;
        const float center = tileSize * 0.5f;

        switch (direction) {
            case Direction::NORTH: return {originX + center, originY + BELT_PADDING};
            case Direction::EAST:  return {originX + tileSize - BELT_PADDING, originY + center};
            case Direction::SOUTH: return {originX + center, originY + tileSize - BELT_PADDING};
            case Direction::WEST:  return {originX + BELT_PADDING, originY + center};
        }

        return {originX + center, originY + center};
    }

    Vector2 GetItemPosition(
        const Building& building,
        const ConveyorComponent& conveyor,
        uint16_t progress) {

        const Vector2 inputPosition = GetEdgePosition(building, conveyor.inputDirection);
        const Vector2 outputPosition = GetEdgePosition(building, building.direction);
        const float t = static_cast<float>(progress) / CONVEYOR_PROGRESS_PER_TILE;

        if (conveyor.layout == ConveyorLayout::STRAIGHT) {
            return Vector2Lerp(inputPosition, outputPosition, t);
        }

        const Vector2 center = {
            (inputPosition.x + outputPosition.x) * 0.5f,
            (inputPosition.y + outputPosition.y) * 0.5f
        };

        return t < 0.5f
            ? Vector2Lerp(inputPosition, center, t * 2.0f)
            : Vector2Lerp(center, outputPosition, (t - 0.5f) * 2.0f);
    }

    Vector2 GetDirectionVector(Direction direction) {
        switch (direction) {
            case Direction::NORTH: return {0.0f, -1.0f};
            case Direction::EAST:  return {1.0f, 0.0f};
            case Direction::SOUTH: return {0.0f, 1.0f};
            case Direction::WEST:  return {-1.0f, 0.0f};
        }

        return {0.0f, 0.0f};
    }

    Color GetItemColor(ItemType itemType) {
        switch (itemType) {
            case ItemType::IRON_ORE:   return ORANGE;
            case ItemType::COPPER_ORE: return Color{184, 115, 51, 255};
            case ItemType::COAL:       return BLACK;
            case ItemType::WATER:      return SKYBLUE;
            case ItemType::IRON_INGOT: return LIGHTGRAY;
            case ItemType::COPPER_INGOT: return Color{205, 127, 50, 255};
            default:                   return WHITE;
        }
    }

    void DrawBelt(const Building& building, const ConveyorComponent& conveyor) {
        const float tileSize = static_cast<float>(Engine::Config::TILE_SIZE);
        const float originX = building.position.x * tileSize;
        const float originY = building.position.y * tileSize;
        const Rectangle beltBounds = {originX, originY, tileSize, tileSize};

        DrawRectangleRec(beltBounds, Color{39, 43, 47, 255});
        DrawRectangleLinesEx(beltBounds, 1.0f, Color{112, 121, 128, 255});

        const Vector2 center = {originX + tileSize * 0.5f, originY + tileSize * 0.5f};
        const Vector2 direction = GetDirectionVector(building.direction);
        const Vector2 perpendicular = {-direction.y, direction.x};
        const float halfTrackWidth = 9.0f;

        // A broad directional track makes the belt orientation readable even
        // when several belts are adjacent or the camera is zoomed out.
        DrawLineEx(
            GetEdgePosition(building, conveyor.inputDirection),
            center,
            18.0f,
            Color{75, 93, 82, 255}
        );

        DrawLineEx(
            center,
            GetEdgePosition(building, building.direction),
            18.0f,
            Color{75, 93, 82, 255}
        );

        const Vector2 arrowTip = {
            center.x + direction.x * 11.0f,
            center.y + direction.y * 11.0f
        };
        const Vector2 arrowBase = {
            center.x - direction.x * 5.0f,
            center.y - direction.y * 5.0f
        };

        DrawTriangle(
            arrowTip,
            {arrowBase.x + perpendicular.x * halfTrackWidth, arrowBase.y + perpendicular.y * halfTrackWidth},
            {arrowBase.x - perpendicular.x * halfTrackWidth, arrowBase.y - perpendicular.y * halfTrackWidth},
            YELLOW
        );

        DrawTriangleLines(
            arrowTip,
            {arrowBase.x + perpendicular.x * halfTrackWidth, arrowBase.y + perpendicular.y * halfTrackWidth},
            {arrowBase.x - perpendicular.x * halfTrackWidth, arrowBase.y - perpendicular.y * halfTrackWidth},
            WHITE
        );
    }

    const Building* GetBuildingAt(
        const Data::WorldData::Map& map,
        Data::CoreData::Vector2Int position) {

        for (int i = 0; i < map.buildingCount; ++i) {
            const Building& building = map.buildings[i];

            if (position.x >= building.position.x &&
                position.x < building.position.x + building.size.x &&
                position.y >= building.position.y &&
                position.y < building.position.y + building.size.y) {
                return &building;
            }
        }

        return nullptr;
    }

    void DrawPreviewArrow(
        Data::CoreData::Vector2Int position,
        Direction direction,
        Color color) {

        const float tileSize = static_cast<float>(Engine::Config::TILE_SIZE);
        const float originX = position.x * tileSize;
        const float originY = position.y * tileSize;
        const Vector2 center = {originX + tileSize * 0.5f, originY + tileSize * 0.5f};
        const Vector2 directionVector = GetDirectionVector(direction);
        const Vector2 perpendicular = {-directionVector.y, directionVector.x};
        const Vector2 tip = {
            center.x + directionVector.x * 10.0f,
            center.y + directionVector.y * 10.0f
        };
        const Vector2 base = {
            center.x - directionVector.x * 5.0f,
            center.y - directionVector.y * 5.0f
        };

        DrawTriangle(
            tip,
            {base.x + perpendicular.x * 7.0f, base.y + perpendicular.y * 7.0f},
            {base.x - perpendicular.x * 7.0f, base.y - perpendicular.y * 7.0f},
            color
        );
    }

} // namespace

namespace Interface::World::ConveyorRenderer {

    void Draw(const Data::WorldData::Map& map) {
        for (int i = 0; i < map.buildingCount; ++i) {
            const Building& building = map.buildings[i];

            if (building.type != BuildingType::CONVEYOR_BELT ||
                building.conveyorIndex < 0 ||
                building.conveyorIndex >= map.conveyorCount) {
                continue;
            }

            const ConveyorComponent& conveyor = map.conveyors[building.conveyorIndex];
            DrawBelt(building, conveyor);

            for (int itemIndex = 0; itemIndex < conveyor.itemCount; ++itemIndex) {
                const ConveyorItem& conveyorItem = conveyor.items[itemIndex];
                const Vector2 itemPosition = GetItemPosition(building, conveyor, conveyorItem.progress);

                DrawCircleV(itemPosition, ITEM_RADIUS, GetItemColor(conveyorItem.item.type));
                DrawCircleLines(
                    static_cast<int>(itemPosition.x),
                    static_cast<int>(itemPosition.y),
                    ITEM_RADIUS,
                    RAYWHITE
                );
            }
        }
    }

    void DrawPlacementPreview(
        const Data::WorldData::Map& map,
        const Data::EntityData::Player& player,
        const Data::UIData::BuildingMenuState& buildingMenu) {

        const auto& preview = buildingMenu.conveyorPreview;

        if (!preview.isActive || !preview.isDirectionLocked) {
            return;
        }

        const bool isHorizontal =
            preview.direction == Direction::EAST ||
            preview.direction == Direction::WEST;
        const int length = isHorizontal
            ? std::abs(preview.endTile.x - preview.startTile.x)
            : std::abs(preview.endTile.y - preview.startTile.y);
        const int step =
            preview.direction == Direction::EAST || preview.direction == Direction::SOUTH
            ? 1
            : -1;
        const auto playerTile = Systems::MapSystem::PixelToTile(
            player.position.x,
            player.position.y
        );
        const float tileSize = static_cast<float>(Engine::Config::TILE_SIZE);

        for (int offset = 0; offset <= length; ++offset) {
            const Data::CoreData::Vector2Int position = isHorizontal
                ? Data::CoreData::Vector2Int{preview.startTile.x + offset * step, preview.startTile.y}
                : Data::CoreData::Vector2Int{preview.startTile.x, preview.startTile.y + offset * step};

            if (std::abs(position.x - playerTile.x) > BUILD_RANGE ||
                std::abs(position.y - playerTile.y) > BUILD_RANGE ||
                !Systems::MapSystem::IsInsideWorld(
                    map,
                    Systems::MapSystem::WorldToChunk(position))) {
                continue;
            }

            const Building* building = GetBuildingAt(map, position);

            if (building && building->type != BuildingType::CONVEYOR_BELT) {
                continue;
            }

            const Color color = building ? SKYBLUE : GREEN;

            DrawRectangleRec(
                {
                    position.x * tileSize + 2.0f,
                    position.y * tileSize + 2.0f,
                    tileSize - 4.0f,
                    tileSize - 4.0f
                },
                Fade(color, 0.55f)
            );
            DrawPreviewArrow(position, preview.direction, color);
        }
    }

} // namespace Interface::World::ConveyorRenderer
