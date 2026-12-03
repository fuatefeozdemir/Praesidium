#pragma once

#include "../../Data/WorldData/MapData.h"
#include "../../Data/EntityData/ActionData.h"

namespace Interface::World::ConveyorRenderer {

    // Draws conveyor belts and the items travelling on them.
    void Draw(const Data::WorldData::Map& map);

    // Draws the current client-side conveyor placement preview.
    void DrawPlacementPreview(const Data::EntityData::ConveyorPlacementPlan& plan);

} // namespace Interface::World::ConveyorRenderer
