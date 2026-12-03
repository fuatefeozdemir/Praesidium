#pragma once

#include "../Data/WorldData/MapData.h"

namespace Systems::PowerSystem {

    void Update(Data::WorldData::Map& map);
    bool HasPower(const Data::WorldData::Map& map, const Data::WorldData::Building& building);

} // namespace Systems::PowerSystem
