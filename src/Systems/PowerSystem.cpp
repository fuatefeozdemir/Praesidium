#include "../../include/Systems/PowerSystem.h"

#include <algorithm>
#include <vector>

#include "../../include/Systems/BuildingSystem.h"

namespace {

    using namespace Data::WorldData;

    constexpr int COAL_BURN_TICKS = 30 * 60;
    constexpr int POWER_RANGE_TILES = 8;

    struct GeneratorOutput {
        const Building* building;
        int remaining;
    };

    bool IsInRange(const Building& generator, const Building& consumer) {
        const auto [gx, gy] = generator.position;
        const auto [cx, cy] = consumer.position;
        const int dx = std::max({0, cx - (gx + generator.size.x - 1), gx - (cx + consumer.size.x - 1)});
        const int dy = std::max({0, cy - (gy + generator.size.y - 1), gy - (cy + consumer.size.y - 1)});
        return dx <= POWER_RANGE_TILES && dy <= POWER_RANGE_TILES;
    }

    bool TrySupplyPower(std::vector<GeneratorOutput>& generators, const Building& consumer, int demand) {
        int available = 0;
        for (const auto& generator : generators) {
            if (IsInRange(*generator.building, consumer)) {
                available += generator.remaining;
                if (available >= demand) {
                    break;
                }
            }
        }
        if (available < demand) {
            return false;
        }

        for (auto& generator : generators) {
            if (IsInRange(*generator.building, consumer)) {
                const int supplied = std::min(generator.remaining, demand);
                generator.remaining -= supplied;
                demand -= supplied;
                if (demand == 0) {
                    break;
                }
            }
        }
        return true;
    }

} // namespace

namespace Systems::PowerSystem {

    void Update(Data::WorldData::Map& map) {
        std::vector<GeneratorOutput> generators;
        for (int i = 0; i < map.powerProducerCount; ++i) {
            auto& producer = map.powerProducers[i];
            producer.isActive = false;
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
            generators.push_back({building, producer.generationRate});
        }

        for (int i = 0; i < map.powerConsumerCount; ++i) {
            auto& consumer = map.powerConsumers[i];
            const auto* building = BuildingSystem::GetBuilding(map, consumer.buildingId);
            consumer.isPowered = building && building->state == BuildingState::ACTIVE &&
                TrySupplyPower(generators, *building, consumer.consumptionRate);
        }
    }

    bool HasPower(const Data::WorldData::Map& map, const Data::WorldData::Building& building) {
        return building.powerConsumerIndex < 0 || map.powerConsumers[building.powerConsumerIndex].isPowered;
    }

} // namespace Systems::PowerSystem
