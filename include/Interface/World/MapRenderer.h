#pragma once

#include "../../Data/WorldData/MapData.h"
#include "../../Data/UIData/BuildingMenuData.h"
#include "../../Systems/StorageSystem.h"

namespace Interface::World::MapRenderer {

    // Draws the entire visible world.
    void Draw(const Data::WorldData::Map& map);
    void DrawBuildingPlacementPreview(const Data::UIData::BuildingMenuState& menu);
    void DrawStorageTooltip(const Systems::StorageSystem::StorageSummary& summary, Vector2 cursor);

} // namespace Interface::World::MapRenderer
