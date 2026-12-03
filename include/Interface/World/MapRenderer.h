#pragma once

#include "../../Data/WorldData/MapData.h"
#include "../../Data/EntityData/PlayerData.h"
#include "../../Data/CoreData/UserSettings.h"
#include "../../Data/UIData/BuildingMenuData.h"
#include "../../Systems/StorageSystem.h"

namespace Interface::World::MapRenderer {

    void Initialize();
    void Close();

    // Draws the entire visible world.
    void Draw(const Data::WorldData::Map& map);
    void DrawBuildingPlacementPreview(const Data::UIData::BuildingMenuState& menu);
    void DrawPowerCables(const Data::WorldData::Map& map, const Data::UIData::PowerWiringState& wiring);
    void DrawStorageTooltip(const Systems::StorageSystem::StorageSummary& summary, Vector2 cursor);
    void DrawBurnerTooltip(const Data::WorldData::Map& map, const Data::WorldData::Building& furnace,
                           const Data::EntityData::Player& player, Vector2 cursor, bool isBuildMode,
                           const Data::CoreData::UserSettings& settings);
    void DrawGeneratorTooltip(const Data::WorldData::Map& map, const Data::WorldData::Building& generator,
                              Vector2 cursor, bool canReach, bool isBuildMode,
                              const Data::CoreData::UserSettings& settings);

} // namespace Interface::World::MapRenderer
