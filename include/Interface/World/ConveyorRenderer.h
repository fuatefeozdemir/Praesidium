#pragma once

#include "../../Data/WorldData/MapData.h"
#include "../../Data/EntityData/PlayerData.h"
#include "../../Data/UIData/BuildingMenuData.h"

namespace Interface::World::ConveyorRenderer {

    // Draws conveyor belts and the items travelling on them.
    void Draw(const Data::WorldData::Map& map);

    // Draws the current client-side conveyor placement preview.
    void DrawPlacementPreview(
        const Data::WorldData::Map& map,
        const Data::EntityData::Player& player,
        const Data::UIData::BuildingMenuState& buildingMenu
    );

} // namespace Interface::World::ConveyorRenderer
