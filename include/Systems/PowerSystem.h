#pragma once

#include "../Data/WorldData/MapData.h"

namespace Systems::PowerSystem {

    void Update(Data::WorldData::Map& map);
    bool HasPower(const Data::WorldData::Map& map, const Data::WorldData::Building& building);
    bool IsPowerNode(const Data::WorldData::Building& building);
    bool CanToggleCable(const Data::WorldData::Map& map, Data::WorldData::BuildingId first, Data::WorldData::BuildingId second);
    bool ToggleCable(Data::WorldData::Map& map, Data::WorldData::BuildingId first, Data::WorldData::BuildingId second);

} // namespace Systems::PowerSystem
