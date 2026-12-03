#pragma once

#include "../Data/EntityData/ActionData.h"
#include "../Data/EntityData/PlayerData.h"
#include "../Data/WorldData/MapData.h"

namespace Systems::InteractionSystem {

    const Data::WorldData::Building* FindBurnerFurnace(
        const Data::WorldData::Map& map,
        Data::CoreData::Vector2Int position
    );
    bool CanReachBurnerFurnace(
        const Data::EntityData::Player& player,
        const Data::WorldData::Building& furnace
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
