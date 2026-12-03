#pragma once

#include "../../Data/WorldData/MapData.h"
#include "../../Data/UIData/BuildingMenuData.h"

namespace Interface::World::MapRenderer {

    // Draws the entire visible world.
    void Draw(const Data::WorldData::Map& map);
    void DrawBuildingPlacementPreview(const Data::UIData::BuildingMenuState& menu);

} // namespace Interface::World::MapRenderer
