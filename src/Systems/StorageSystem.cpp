#include "../../include/Systems/StorageSystem.h"

#include <unordered_set>
#include <vector>

#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/MapSystem.h"

namespace {

    using namespace Data::WorldData;
    using Data::CoreData::Vector2Int;

    const Building* GetStorageAt(const Map& map, Vector2Int position) {
        const auto* tile = Systems::MapSystem::GetTile(map, position);
        if (!tile || tile->buildingId == Systems::BuildingSystem::INVALID_BUILDING_ID) {
            return nullptr;
        }
        const auto* building = Systems::BuildingSystem::GetBuilding(map, tile->buildingId);
        return building && building->type == BuildingType::STORAGE ? building : nullptr;
    }

    template <typename Visitor>
    bool VisitConnectedStorage(const Map& map, const Building& origin, Visitor visit) {
        if (visit(origin)) {
            return true;
        }

        constexpr Direction sides[]{Direction::NORTH, Direction::EAST, Direction::SOUTH, Direction::WEST};
        std::vector<const Building*> group{&origin};
        std::unordered_set<BuildingId> visited{origin.id};
        for (std::size_t i = 0; i < group.size(); ++i) {
            const auto position = group[i]->position;
            for (const auto side : sides) {
                const auto* neighbor = GetStorageAt(map, GetAdjacentPosition(position, side));
                if (!neighbor || !visited.insert(neighbor->id).second) {
                    continue;
                }
                if (visit(*neighbor)) {
                    return true;
                }
                group.push_back(neighbor);
            }
        }
        return false;
    }

} // namespace

namespace Systems::StorageSystem {

    bool HasStorageAt(const Data::WorldData::Map& map, Data::CoreData::Vector2Int position) {
        return GetStorageAt(map, position) != nullptr;
    }

    StorageSummary GetSummary(const Data::WorldData::Map& map, Data::CoreData::Vector2Int position) {
        StorageSummary summary;
        const auto* storage = GetStorageAt(map, position);
        if (!storage) {
            return summary;
        }

        const int capacityPerTile = GetBuildingDefinition(BuildingType::STORAGE)->storageCapacity;
        VisitConnectedStorage(map, *storage, [&](const Building& member) {
            const auto& inventory = map.inventories[member.inventoryIndex];
            for (std::size_t i = 0; i < summary.items.size(); ++i) {
                summary.items[i] += inventory.items[i];
                summary.itemCount += inventory.items[i];
            }
            summary.capacity += capacityPerTile;
            return false;
        });
        return summary;
    }

    bool TryStore(Data::WorldData::Map& map, const Data::WorldData::Building& storage, Data::WorldData::ItemType type) {
        if (storage.type != BuildingType::STORAGE ||
            (type != ItemType::IRON_INGOT && type != ItemType::COPPER_INGOT)) {
            return false;
        }

        const int capacityPerTile = GetBuildingDefinition(BuildingType::STORAGE)->storageCapacity;
        return VisitConnectedStorage(map, storage, [&](const Building& member) {
            auto& inventory = map.inventories[member.inventoryIndex];
            if (inventory.GetStoredItemCount() >= capacityPerTile) {
                return false;
            }
            ++inventory.items[static_cast<int>(type)];
            return true;
        });
    }

} // namespace Systems::StorageSystem
