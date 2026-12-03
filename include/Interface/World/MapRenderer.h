#pragma once

#include "../../Data/WorldData/MapData.h"
#include "../../Data/EntityData/PlayerData.h"
#include "../../Data/UIData/BuildingMenuData.h"
#include "../../Systems/StorageSystem.h"

namespace Interface::World::MapRenderer {

    // Draws the entire visible world.
    void Draw(const Data::WorldData::Map& map);
    void DrawBuildingPlacementPreview(const Data::UIData::BuildingMenuState& menu);
    void DrawStorageTooltip(const Systems::StorageSystem::StorageSummary& summary, Vector2 cursor);
    void DrawBurnerTooltip(const Data::WorldData::Map& map, const Data::WorldData::Building& furnace,
                           const Data::EntityData::Player& player, Vector2 cursor, bool isBuildMode);

} // namespace Interface::World::MapRenderer
