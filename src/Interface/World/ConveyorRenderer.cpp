#include "../../../include/Interface/World/ConveyorRenderer.h"

#include "raylib.h"
#include "raymath.h"

#include "../../../include/Engine/Config/WorldConfig.h"

namespace {

    using namespace Data::WorldData;

    constexpr float BELT_PADDING = 4.0f;
    constexpr float ITEM_RADIUS = 6.0f;
    constexpr float TILE_SIZE = Engine::Config::TILE_SIZE;

    Rectangle GetTileBounds(Data::CoreData::Vector2Int position) {
        return {position.x * TILE_SIZE, position.y * TILE_SIZE, TILE_SIZE, TILE_SIZE};
    }

    Vector2 GetTileCenter(Data::CoreData::Vector2Int position) {
        const auto bounds = GetTileBounds(position);
        return {bounds.x + TILE_SIZE * 0.5f, bounds.y + TILE_SIZE * 0.5f};
    }

    Vector2 GetEdgePosition(Data::CoreData::Vector2Int position, Direction direction) {
        const auto center = GetTileCenter(position);
        constexpr float offset = TILE_SIZE * 0.5f - BELT_PADDING;

        switch (direction) {
            case Direction::NORTH: return {center.x, center.y - offset};
            case Direction::EAST:  return {center.x + offset, center.y};
            case Direction::SOUTH: return {center.x, center.y + offset};
            case Direction::WEST:  return {center.x - offset, center.y};
        }

        return center;
    }

    Vector2 GetItemPosition(
        const Building& building,
        const ConveyorComponent& conveyor,
        uint16_t progress) {

        const Vector2 inputPosition = GetEdgePosition(building.position, conveyor.inputDirection);
        const Vector2 outputPosition = GetEdgePosition(building.position, building.direction);
        const float t = Clamp(static_cast<float>(progress) / CONVEYOR_PROGRESS_PER_TILE, 0.0f, 1.0f);

        if (conveyor.layout == ConveyorLayout::STRAIGHT) {
            return Vector2Lerp(inputPosition, outputPosition, t);
        }

        const Vector2 center = GetTileCenter(building.position);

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

    void DrawBeltTrack(
        Data::CoreData::Vector2Int position,
        Direction input,
        Direction output,
        Color trackColor,
        Color arrowColor) {

        const Vector2 center = GetTileCenter(position);
        const Vector2 direction = GetDirectionVector(output);
        const Vector2 perpendicular = {-direction.y, direction.x};
        constexpr float halfTrackWidth = 9.0f;

        DrawLineEx(GetEdgePosition(position, input), center, 18.0f, trackColor);
        DrawLineEx(center, GetEdgePosition(position, output), 18.0f, trackColor);

        const Vector2 tip{center.x + direction.x * 11.0f, center.y + direction.y * 11.0f};
        const Vector2 base{center.x - direction.x * 5.0f, center.y - direction.y * 5.0f};
        const Vector2 left{base.x + perpendicular.x * halfTrackWidth, base.y + perpendicular.y * halfTrackWidth};
        const Vector2 right{base.x - perpendicular.x * halfTrackWidth, base.y - perpendicular.y * halfTrackWidth};
        DrawTriangle(tip, left, right, arrowColor);
        DrawTriangleLines(tip, left, right, WHITE);
    }

    void DrawBelt(const Building& building, const ConveyorComponent& conveyor) {
        const Rectangle bounds = GetTileBounds(building.position);
        DrawRectangleRec(bounds, Color{39, 43, 47, 255});
        DrawRectangleLinesEx(bounds, 1.0f, Color{112, 121, 128, 255});
        DrawBeltTrack(building.position, conveyor.inputDirection, building.direction, Color{75, 93, 82, 255}, YELLOW);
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

    void DrawPlacementPreview(const Data::EntityData::ConveyorPlacementPlan& plan) {
        for (const auto& tile : plan.tiles) {
            const Color color = !plan.canPlace ? RED : (tile.existingBeltId == -1 ? GREEN : SKYBLUE);
            const auto bounds = GetTileBounds(tile.position);
            DrawRectangleRec(bounds, Fade(color, 0.3f));
            DrawRectangleLinesEx(bounds, 1.0f, color);
            DrawBeltTrack(tile.position, tile.inputDirection, tile.outputDirection, Fade(color, 0.6f), color);
        }
    }

} // namespace Interface::World::ConveyorRenderer
