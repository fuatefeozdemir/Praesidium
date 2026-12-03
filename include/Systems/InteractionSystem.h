#pragma once

#include "../Data/EntityData/ActionData.h"
#include "../Data/EntityData/PlayerData.h"
#include "../Data/WorldData/MapData.h"

namespace Systems::InteractionSystem {

    bool CanReachByHand(
        const Data::EntityData::Player& player,
        Data::CoreData::Vector2Int position
    );
    const Data::WorldData::Building* FindReachablePowerNode(
        const Data::EntityData::Player& player,
        const Data::WorldData::Map& map,
        Data::CoreData::Vector2Int position
    );

    Data::EntityData::ConveyorPlacementPlan PlanConveyorPlacement(
        const Data::EntityData::Player& player,
        Data::WorldData::Map& map,
        const Data::EntityData::PlayerAction& action
    );

    bool CanBuildAt(
        const Data::EntityData::Player& player,
        Data::WorldData::Map& map,
        Data::WorldData::BuildingType type,
        Data::CoreData::Vector2Int position
    );

    void ExecuteActionOnServer(
        Data::EntityData::Player& player,
        Data::WorldData::Map& map,
        const Data::EntityData::PlayerAction& action
    );

} // namespace Systems::InteractionSystem
