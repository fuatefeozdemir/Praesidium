#pragma once

#include <array>

#include "../Data/WorldData/MapData.h"

namespace Systems::StorageSystem {

    struct StorageSummary {
        std::array<int, static_cast<int>(Data::WorldData::ItemType::MAX_ITEM_COUNT)> items{};
        int itemCount = 0;
        int capacity = 0;
    };

    bool HasStorageAt(const Data::WorldData::Map& map, Data::CoreData::Vector2Int position);
    StorageSummary GetSummary(const Data::WorldData::Map& map, Data::CoreData::Vector2Int position);
    bool TryStore(Data::WorldData::Map& map, const Data::WorldData::Building& storage, Data::WorldData::ItemType type);

} // namespace Systems::StorageSystem
