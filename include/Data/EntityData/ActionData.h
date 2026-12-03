#pragma once

#include <vector>

#include "../CoreData/Vector2Int.h"
#include "../WorldData/BuildingData.h"

namespace Data::EntityData {

    enum class ActionType {
        NONE,
        MINE_ORE,
        BUILD,
        PLACE_CONVEYOR_LINE,
        DEMOLISH,
        LOAD_BUILDING_INPUTS,
        TAKE_BURNER_OUTPUT,
        TOGGLE_POWER_CABLE
    };

    struct PlayerAction {
        // TODO: Replace playerID with an EntityId when multiplayer support is implemented.
        int playerID = 0;

        ActionType type = ActionType::NONE;

        // Target tile
        Data::CoreData::Vector2Int targetPos = {0, 0};

        // Start tile used by conveyor placement actions.
        Data::CoreData::Vector2Int startPos = {0, 0};

        // Building type for BUILD action
        Data::WorldData::BuildingType buildType = Data::WorldData::BuildingType::NONE;

        // For a conveyor route, this picks the first axis or the single tile's output.
        Data::WorldData::Direction direction = Data::WorldData::Direction::NORTH;
        Data::WorldData::BuildingId cableStartId = -1;
    };

    struct PlannedConveyorTile {
        Data::CoreData::Vector2Int position;
        Data::WorldData::Direction inputDirection = Data::WorldData::Direction::SOUTH;
        Data::WorldData::Direction outputDirection = Data::WorldData::Direction::NORTH;
        Data::WorldData::BuildingId existingBeltId = -1;
    };

    struct ConveyorPlacementPlan {
        std::vector<PlannedConveyorTile> tiles;
        bool canPlace = false;
    };

} // namespace Data::EntityData
