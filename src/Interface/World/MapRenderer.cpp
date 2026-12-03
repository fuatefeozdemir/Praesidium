#include "../../../include/Interface/World/MapRenderer.h"

#include "raylib.h"
#include "../../../include/Engine/Config/WorldConfig.h"

#include "../../../include/Systems/ChunkSystem.h"

namespace {

    constexpr float TILE_SIZE_PIXELS = Engine::Config::TILE_SIZE;

    void DrawJunctionPort(Vector2 center, Data::WorldData::Direction side, bool isOutput) {
        const auto step = GetAdjacentPosition({0, 0}, side);
        const Vector2 outward{static_cast<float>(step.x), static_cast<float>(step.y)};
        const Vector2 edge{center.x + outward.x * 14.0f, center.y + outward.y * 14.0f};
        const Color color = isOutput ? YELLOW : RAYWHITE;
        DrawLineEx(center, edge, 2.0f, color);

        const Vector2 direction = isOutput ? outward : Vector2{-outward.x, -outward.y};
        const Vector2 tip{center.x + outward.x * 10.0f + direction.x * 3.0f,
                          center.y + outward.y * 10.0f + direction.y * 3.0f};
        const Vector2 base{tip.x - direction.x * 6.0f, tip.y - direction.y * 6.0f};
        DrawTriangle(tip, {base.x - direction.y * 4.0f, base.y + direction.x * 4.0f},
                     {base.x + direction.y * 4.0f, base.y - direction.x * 4.0f}, color);
    }

    void DrawJunctionPorts(Rectangle bounds, Data::WorldData::BuildingType type, Data::WorldData::Direction direction) {
        const auto ports = GetJunctionPorts(type, direction);
        const Vector2 center{bounds.x + bounds.width * 0.5f, bounds.y + bounds.height * 0.5f};
        for (int i = 0; i < ports.inputCount; ++i) {
            DrawJunctionPort(center, ports.inputs[i], false);
        }
        for (int i = 0; i < ports.outputCount; ++i) {
            DrawJunctionPort(center, ports.outputs[i], true);
        }
    }

    void DrawFloor(
        const Data::WorldData::Tile& tile,
        float posX,
        float posY) {

        Color color = DARKGRAY;

        switch (tile.floor) {

            case Data::WorldData::FloorType::DIRT:
                color = BROWN;
                break;

            case Data::WorldData::FloorType::SAND:
                color = YELLOW;
                break;

            case Data::WorldData::FloorType::WATER:
                color = BLUE;
                break;

            default:
                break;
        }

        DrawRectangleRec(
            { posX, posY, TILE_SIZE_PIXELS, TILE_SIZE_PIXELS },
            color
        );

        // TODO: Move grid rendering to the debug renderer.
        DrawRectangleLinesEx(
            { posX, posY, TILE_SIZE_PIXELS, TILE_SIZE_PIXELS },
            1.0f,
            Fade(BLACK, 0.1f)
        );
    }

    void DrawOre(
        const Data::WorldData::Tile& tile,
        float posX,
        float posY) {

        if (tile.ore == Data::WorldData::ItemType::NONE) {
            return;
        }

        Color color = MAGENTA;

        switch (tile.ore) {

            case Data::WorldData::ItemType::IRON_ORE:
                color = ORANGE;
                break;

            case Data::WorldData::ItemType::COAL:
                color = BLACK;
                break;

            default:
                break;
        }

        const float padding = TILE_SIZE_PIXELS / 4.0f;
        const float size = TILE_SIZE_PIXELS / 2.0f;

        DrawRectangleRec(
            {
                posX + padding,
                posY + padding,
                size,
                size
            },
            color
        );
    }

    void DrawBuilding(
        const Data::WorldData::Map& map,
        const Data::WorldData::Building& building,
        float posX,
        float posY,
        float width,
        float height) {

        Color color = RED;

        switch (building.type) {

            case Data::WorldData::BuildingType::MINER:
                color = BLUE;
                break;

            case Data::WorldData::BuildingType::FURNACE:
                color = MAROON;
                break;

            case Data::WorldData::BuildingType::CONVEYOR_BELT:
                color = GREEN;
                break;
            case Data::WorldData::BuildingType::MERGER:
                color = DARKBLUE;
                break;
            case Data::WorldData::BuildingType::SPLITTER:
                color = DARKPURPLE;
                break;
            case Data::WorldData::BuildingType::STORAGE:
                color = DARKGREEN;
                break;

            default:
                break;
        }

        DrawRectangleRec(
            { posX, posY, width, height },
            color
        );

        DrawRectangleLinesEx(
            { posX, posY, width, height },
            2.0f,
            RAYWHITE
        );
        if (IsConveyorJunction(building.type)) {
            DrawJunctionPorts({posX, posY, width, height}, building.type, building.direction);
        } else if (building.type == Data::WorldData::BuildingType::STORAGE && building.inventoryIndex >= 0) {
            const int count = map.inventories[building.inventoryIndex].GetStoredItemCount();
            const int capacity = GetBuildingDefinition(building.type)->storageCapacity;
            constexpr int fontSize = 10;
            const char* label = TextFormat("%d/%d", count, capacity);
            DrawText(
                label,
                static_cast<int>(posX + (width - MeasureText(label, fontSize)) * 0.5f),
                static_cast<int>(posY + (height - fontSize) * 0.5f),
                fontSize,
                count >= capacity ? GOLD : RAYWHITE
            );
        }
    }

    void DrawBuildings(const Data::WorldData::Map& map) {

        // TODO:
        // Replace this with the future BuildingRenderer.
        // Buildings should eventually be rendered through
        // the spatial index instead of iterating over every building.

        for (int i = 0; i < map.buildingCount; ++i) {

            const auto& building = map.buildings[i];

            // Conveyors have their own renderer so that item progress and
            // direction can be visualized independently from other buildings.
            if (building.type == Data::WorldData::BuildingType::CONVEYOR_BELT) {
                continue;
            }

            DrawBuilding(
                map,
                building,
                building.position.x * TILE_SIZE_PIXELS,
                building.position.y * TILE_SIZE_PIXELS,
                building.size.x * TILE_SIZE_PIXELS,
                building.size.y * TILE_SIZE_PIXELS
            );
        }
    }

    void DrawChunk(const Data::WorldData::Chunk& chunk) {

        for (int i = 0; i < Data::WorldData::CHUNK_SIZE * Data::WorldData::CHUNK_SIZE; ++i) {

            const auto& tile = chunk.tiles[i];

            const int localX = i % Data::WorldData::CHUNK_SIZE;
            const int localY = i / Data::WorldData::CHUNK_SIZE;

            const int worldX =
                chunk.position.x * Data::WorldData::CHUNK_SIZE + localX;

            const int worldY =
                chunk.position.y * Data::WorldData::CHUNK_SIZE + localY;

            const float posX = worldX * TILE_SIZE_PIXELS;
            const float posY = worldY * TILE_SIZE_PIXELS;

            DrawFloor(tile, posX, posY);
            DrawOre(tile, posX, posY);
        }
    }

    void DrawDebug(const Data::WorldData::Map&) {

        // TODO:
        // Render chunk boundaries, power networks,
        // logistics overlays and other debug information.
    }

} // namespace

namespace Interface::World::MapRenderer {

    void DrawBuildingPlacementPreview(const Data::UIData::BuildingMenuState& menu) {
        const auto& preview = menu.buildingPreview;
        const auto* definition = Data::WorldData::GetBuildingDefinition(menu.selectedBuilding);
        if (!preview.isVisible || !definition) {
            return;
        }

        const Rectangle bounds{
            preview.tile.x * TILE_SIZE_PIXELS,
            preview.tile.y * TILE_SIZE_PIXELS,
            definition->defaultSize.x * TILE_SIZE_PIXELS,
            definition->defaultSize.y * TILE_SIZE_PIXELS
        };
        const Color color = preview.canPlace ? GREEN : RED;
        DrawRectangleRec(bounds, Fade(color, 0.35f));
        DrawRectangleLinesEx(bounds, 2.0f, color);
        if (IsConveyorJunction(menu.selectedBuilding)) {
            DrawJunctionPorts(bounds, menu.selectedBuilding, preview.direction);
        }
    }

    void Draw(const Data::WorldData::Map& map) {

        // Draw only chunks inside the current camera view.
        for (const auto* chunk : Systems::ChunkSystem::GetVisibleChunks()) {
            DrawChunk(*chunk);
        }

        DrawBuildings(map);
        DrawDebug(map);
    }

} // namespace Interface::World::MapRenderer
