#include "../../include/Systems/PowerSystem.h"

#include <algorithm>

#include "../../include/Systems/BuildingSystem.h"

namespace {

    using namespace Data::WorldData;

    constexpr int COAL_BURN_TICKS = 30 * 60;
    constexpr int CABLE_REACH_TILES = 8;

    auto FindCable(const PowerGrid& grid, BuildingId first, BuildingId second) {
        return std::ranges::find_if(grid.cables, [=](const PowerCable& cable) {
            return cable.Contains(first) && cable.Contains(second);
        });
    }

    bool CanAddCable(const Map& map, BuildingId first, BuildingId second) {
        using namespace Systems;

        const auto* a = BuildingSystem::GetBuilding(map, first);
        const auto* b = BuildingSystem::GetBuilding(map, second);
        if (!a || !b || !PowerSystem::IsPowerNode(*a) || !PowerSystem::IsPowerNode(*b)) {
            return false;
        }

        const bool aIsPole = a->type == BuildingType::POWER_POLE;
        const bool bIsPole = b->type == BuildingType::POWER_POLE;
        if (!aIsPole && !bIsPole) {
            return false;
        }

        // Measure the span between building centers in half-tile units.
        const auto dx = 2LL * (a->position.x - b->position.x) + a->size.x - b->size.x;
        const auto dy = 2LL * (a->position.y - b->position.y) + a->size.y - b->size.y;
        constexpr int reach = 2 * CABLE_REACH_TILES;
        if (dx * dx + dy * dy > reach * reach) {
            return false;
        }

        // Machines and generators are terminals. Only poles can relay power.
        return std::ranges::none_of(map.powerGrid.cables, [&](const PowerCable& cable) {
            return (!aIsPole && cable.Contains(first)) || (!bIsPole && cable.Contains(second));
        });
    }

    void RebuildNetworks(PowerGrid& grid) {
        std::unordered_map<BuildingId, std::vector<BuildingId>> neighbors;
        for (const auto& cable : grid.cables) {
            neighbors[cable.first].push_back(cable.second);
            neighbors[cable.second].push_back(cable.first);
        }

        grid.networkByNode.clear();
        grid.availablePower.clear();
        std::vector<BuildingId> pending;
        for (const auto& [node, connections] : neighbors) {
            const auto network = grid.availablePower.size();
            if (!grid.networkByNode.emplace(node, network).second) {
                continue;
            }

            grid.availablePower.push_back(0);
            pending.clear();
            pending.push_back(node);
            for (std::size_t i = 0; i < pending.size(); ++i) {
                for (const auto neighbor : neighbors.at(pending[i])) {
                    if (grid.networkByNode.emplace(neighbor, network).second) {
                        pending.push_back(neighbor);
                    }
                }
            }
        }
        grid.topologyDirty = false;
    }

} // namespace

namespace Systems::PowerSystem {

    bool IsPowerNode(const Data::WorldData::Building& building) {
        return building.type == BuildingType::POWER_POLE ||
            building.powerProducerIndex >= 0 || building.powerConsumerIndex >= 0;
    }

    bool CanToggleCable(const Map& map, BuildingId first, BuildingId second) {
        return first != second && (FindCable(map.powerGrid, first, second) != map.powerGrid.cables.end() ||
            CanAddCable(map, first, second));
    }

    bool ToggleCable(Map& map, BuildingId first, BuildingId second) {
        if (first == second) {
            return false;
        }

        auto& grid = map.powerGrid;
        const auto cable = FindCable(grid, first, second);
        if (cable != grid.cables.end()) {
            grid.cables.erase(cable);
        } else {
            if (!CanAddCable(map, first, second)) {
                return false;
            }
            grid.cables.push_back({first, second});
        }
        grid.topologyDirty = true;
        return true;
    }

    void Update(Data::WorldData::Map& map) {
        auto& grid = map.powerGrid;
        if (grid.topologyDirty) {
            RebuildNetworks(grid);
        }
        std::ranges::fill(grid.availablePower, 0);

        for (int i = 0; i < map.powerProducerCount; ++i) {
            auto& producer = map.powerProducers[i];
            producer.isActive = false;
            const auto network = grid.networkByNode.find(producer.buildingId);
            if (network == grid.networkByNode.end()) {
                continue;
            }

            const auto* building = BuildingSystem::GetBuilding(map, producer.buildingId);
            if (!building || building->state != BuildingState::ACTIVE || building->inventoryIndex < 0 ||
                producer.generationRate <= 0) {
                continue;
            }

            if (producer.fuelTicksRemaining == 0) {
                auto& coal = map.inventories[building->inventoryIndex].items[static_cast<int>(ItemType::COAL)];
                if (coal <= 0) {
                    continue;
                }
                --coal;
                producer.fuelTicksRemaining = COAL_BURN_TICKS;
            }

            --producer.fuelTicksRemaining;
            producer.isActive = true;
            grid.availablePower[network->second] += producer.generationRate;
        }

        for (int i = 0; i < map.powerConsumerCount; ++i) {
            auto& consumer = map.powerConsumers[i];
            consumer.isPowered = false;
            const auto network = grid.networkByNode.find(consumer.buildingId);
            if (network == grid.networkByNode.end()) {
                continue;
            }

            const auto* building = BuildingSystem::GetBuilding(map, consumer.buildingId);
            auto& available = grid.availablePower[network->second];
            if (building && building->state == BuildingState::ACTIVE && available >= consumer.consumptionRate) {
                available -= consumer.consumptionRate;
                consumer.isPowered = true;
            }
        }
    }

    bool HasPower(const Data::WorldData::Map& map, const Data::WorldData::Building& building) {
        return building.powerConsumerIndex < 0 || map.powerConsumers[building.powerConsumerIndex].isPowered;
    }

} // namespace Systems::PowerSystem
