#include "../../../include/Interface/World/MapRenderer.h"
#include "../../../include/Engine/Core/UserSettingsStore.h"

#include <algorithm>

#include "raylib.h"
#include "../../../include/Engine/Config/WorldConfig.h"

#include "../../../include/Systems/ChunkSystem.h"
#include "../../../include/Systems/BuildingSystem.h"
#include "../../../include/Systems/InteractionSystem.h"
#include "../../../include/Systems/PowerSystem.h"

namespace {

    constexpr float TILE_SIZE_PIXELS = Engine::Config::TILE_SIZE;

    Vector2 GetBuildingCenter(const Data::WorldData::Building& building) {
        return {(building.position.x + building.size.x * 0.5f) * TILE_SIZE_PIXELS,
                (building.position.y + building.size.y * 0.5f) * TILE_SIZE_PIXELS};
    }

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

    void DrawStorage(const Data::WorldData::Map& map, Data::CoreData::Vector2Int position, Rectangle bounds) {
        using Data::WorldData::Direction;
        constexpr Direction sides[]{Direction::NORTH, Direction::EAST, Direction::SOUTH, Direction::WEST};
        const Vector2 corners[]{
            {bounds.x, bounds.y},
            {bounds.x + bounds.width, bounds.y},
            {bounds.x + bounds.width, bounds.y + bounds.height},
            {bounds.x, bounds.y + bounds.height}
        };

        DrawRectangleRec(bounds, DARKGREEN);
        for (int i = 0; i < 4; ++i) {
            const auto neighbor = GetAdjacentPosition(position, sides[i]);
            if (!Systems::StorageSystem::HasStorageAt(map, neighbor)) {
                DrawLineEx(corners[i], corners[(i + 1) % 4], 2.0f, RAYWHITE);
            }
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

        if (building.type == Data::WorldData::BuildingType::STORAGE) {
            DrawStorage(map, building.position, {posX, posY, width, height});
            return;
        }

        Color color = RED;

        switch (building.type) {

            case Data::WorldData::BuildingType::MINER:
                color = BLUE;
                break;

            case Data::WorldData::BuildingType::FURNACE:
                color = MAROON;
                break;
            case Data::WorldData::BuildingType::BURNER_FURNACE:
                color = map.productions[building.productionIndex].isProducing ? ORANGE : BROWN;
                break;
            case Data::WorldData::BuildingType::COAL_GENERATOR:
                color = map.powerProducers[building.powerProducerIndex].isActive ? BROWN : DARKGRAY;
                break;
            case Data::WorldData::BuildingType::POWER_POLE:
                color = DARKGRAY;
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
        } else if (building.type == Data::WorldData::BuildingType::POWER_POLE) {
            DrawCircleV(GetBuildingCenter(building), 5.0f, GOLD);
        }
        if (!Systems::PowerSystem::HasPower(map, building)) {
            constexpr int fontSize = 10;
            constexpr const char* label = "NO POWER";
            DrawText(label,
                     static_cast<int>(posX + (width - MeasureText(label, fontSize)) * 0.5f),
                     static_cast<int>(posY + (height - fontSize) * 0.5f),
                     fontSize, YELLOW);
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

    Data::CoreData::Vector2Int GetTooltipPosition(Vector2 cursor, int width, int height) {
        constexpr int gap = 14;
        const int x = static_cast<int>(cursor.x);
        const int y = static_cast<int>(cursor.y);
        return {
            std::max(0, x + gap + width <= GetScreenWidth() ? x + gap : x - gap - width),
            std::max(0, y + gap + height <= GetScreenHeight() ? y + gap : y - gap - height)
        };
    }

    void DrawDebug(const Data::WorldData::Map&) {

        // TODO:
        // Render chunk boundaries, power networks,
        // logistics overlays and other debug information.
    }

} // namespace

namespace Interface::World::MapRenderer {

    void DrawPowerCables(const Data::WorldData::Map& map, const Data::UIData::PowerWiringState& wiring) {
        namespace Buildings = Systems::BuildingSystem;
        for (const auto& cable : map.powerGrid.cables) {
            const auto* from = Buildings::GetBuilding(map, cable.first);
            const auto* to = Buildings::GetBuilding(map, cable.second);
            if (from && to) {
                const auto start = GetBuildingCenter(*from);
                const auto end = GetBuildingCenter(*to);
                DrawLineEx(start, end, 4.0f, BLACK);
                DrawLineEx(start, end, 2.0f, GOLD);
            }
        }

        if (!wiring.isSelected) {
            return;
        }
        const auto* source = Buildings::GetBuilding(map, wiring.startId);
        const auto* target = Buildings::GetBuilding(map, wiring.hoverId);
        if (source) {
            const auto center = GetBuildingCenter(*source);
            DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 8.0f, SKYBLUE);
        }
        if (target && target != source) {
            const auto center = GetBuildingCenter(*target);
            const Color color = !source || wiring.canToggle ? LIME : RED;
            DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 8.0f, color);
            if (source) {
                DrawLineEx(GetBuildingCenter(*source), center, 3.0f, color);
            }
        }
    }

    void DrawStorageTooltip(const Systems::StorageSystem::StorageSummary& summary, Vector2 cursor) {
        if (summary.capacity <= 0) {
            return;
        }

        constexpr int width = 216;
        constexpr int height = 92;
        constexpr int padding = 10;
        constexpr int fontSize = 14;
        const auto [x, y] = GetTooltipPosition(cursor, width, height);

        DrawRectangle(x, y, width, height, Color{24, 30, 28, 245});
        const auto drawRight = [&](const char* label, int lineY, Color color) {
            DrawText(label, x + width - padding - MeasureText(label, fontSize), lineY, fontSize, color);
        };

        const Color fillColor = summary.itemCount >= summary.capacity ? GOLD : LIME;
        DrawText("Depo", x + padding, y + padding, fontSize, RAYWHITE);
        drawRight(TextFormat("%d/%d", summary.itemCount, summary.capacity), y + padding, fillColor);
        const float fill = std::clamp(static_cast<float>(summary.itemCount) / summary.capacity, 0.0f, 1.0f);
        DrawRectangle(x + padding, y + 32, width - padding * 2, 6, DARKGRAY);
        DrawRectangle(x + padding, y + 32, static_cast<int>((width - padding * 2) * fill), 6, fillColor);

        DrawText("Demir kulcesi", x + padding, y + 48, fontSize, RAYWHITE);
        drawRight(TextFormat("%d", summary.items[static_cast<int>(Data::WorldData::ItemType::IRON_INGOT)]),
                  y + 48, RAYWHITE);
        DrawText("Bakir kulcesi", x + padding, y + 69, fontSize, RAYWHITE);
        drawRight(TextFormat("%d", summary.items[static_cast<int>(Data::WorldData::ItemType::COPPER_INGOT)]),
                  y + 69, RAYWHITE);
    }

    void DrawBurnerTooltip(const Data::WorldData::Map& map, const Data::WorldData::Building& furnace,
                           const Data::EntityData::Player& player, Vector2 cursor, bool isBuildMode,
                           const Data::CoreData::UserSettings& settings) {
        using Data::WorldData::ItemType;
        using Data::CoreData::Control;
        using Engine::Core::UserSettingsStore::KeyLabel;
        const auto& inventory = map.inventories[furnace.inventoryIndex];
        const auto& burner = GetBuildingDefinition(furnace.type)->burner;
        const auto& production = map.productions[furnace.productionIndex];
        const int ore = inventory.items[static_cast<int>(burner.inputCapacity.type)];
        const int ingots = inventory.outputItems[static_cast<int>(ItemType::IRON_INGOT)];

        constexpr int width = 272;
        constexpr int height = 132;
        constexpr int fontSize = 14;
        const auto [x, y] = GetTooltipPosition(cursor, width, height);
        DrawRectangle(x, y, width, height, Color{34, 27, 23, 245});
        DrawText("Basit Firin", x + 10, y + 9, fontSize, RAYWHITE);
        if (production.isProducing) {
            DrawText("Uretiliyor", x + 172, y + 9, fontSize, GOLD);
        } else if (ingots > 0) {
            DrawText("Kulce hazir", x + 172, y + 9, fontSize, LIME);
        }

        const auto drawRow = [&](const char* label, const char* furnaceAmount, ItemType type, int offset) {
            const auto slot = std::ranges::find(player.inventory, type, &Data::EntityData::InventorySlot::type);
            const int amount = slot == player.inventory.end() ? 0 : slot->amount;
            DrawText(label, x + 10, y + offset, fontSize, RAYWHITE);
            DrawText(furnaceAmount, x + 150, y + offset, fontSize, RAYWHITE);
            DrawText(TextFormat("%d", amount), x + 214, y + offset, fontSize, RAYWHITE);
        };
        DrawText("Firin", x + 150, y + 30, fontSize, LIGHTGRAY);
        DrawText("Sen", x + 214, y + 30, fontSize, LIGHTGRAY);
        drawRow("Demir cevheri", TextFormat("%d/%d", ore, burner.inputCapacity.amount), burner.inputCapacity.type, 48);
        drawRow("Komur", TextFormat("%d/%d", inventory.fuelCount, burner.fuelCapacity.amount), burner.fuelCapacity.type, 66);
        drawRow("Demir kulcesi", TextFormat("%d", ingots), ItemType::IRON_INGOT, 84);

        const char* controls = TextFormat("%s: Yukle   %s: Kulceyi al",
            KeyLabel(settings.Key(Control::LOAD_INPUTS)).c_str(),
            KeyLabel(settings.Key(Control::TAKE_OUTPUT)).c_str());
        if (isBuildMode) {
            controls = "Insaat modunu kapat";
        } else if (!Systems::InteractionSystem::CanReachByHand(player, furnace.position)) {
            controls = "Firinla etkilesmek icin yaklas";
        }
        DrawText(controls, x + 10, y + 110, fontSize, GOLD);
    }

    void DrawGeneratorTooltip(const Data::WorldData::Map& map, const Data::WorldData::Building& generator,
                              Vector2 cursor, bool canReach, bool isBuildMode,
                              const Data::CoreData::UserSettings& settings) {
        constexpr int width = 252;
        constexpr int height = 72;
        constexpr int fontSize = 14;
        const auto [x, y] = GetTooltipPosition(cursor, width, height);
        const auto& fuel = GetBuildingDefinition(generator.type)->conveyorInputCapacity;
        const int coal = map.inventories[generator.inventoryIndex].items[static_cast<int>(fuel.type)];
        DrawRectangle(x, y, width, height, Color{34, 27, 23, 245});
        DrawText("Komur Jeneratoru", x + 10, y + 9, fontSize, RAYWHITE);
        DrawText(TextFormat("Komur: %d/%d", coal, fuel.amount), x + 10, y + 28, fontSize, RAYWHITE);
        const auto key = Engine::Core::UserSettingsStore::KeyLabel(settings.Key(Data::CoreData::Control::LOAD_INPUTS));
        const char* controls = TextFormat("%s: Komur yukle", key.c_str());
        if (isBuildMode) {
            controls = "Insaat modunu kapat";
        } else if (!canReach) {
            controls = "Yakit yuklemek icin yaklas";
        }
        DrawText(controls, x + 10, y + 49, fontSize, GOLD);
    }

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
