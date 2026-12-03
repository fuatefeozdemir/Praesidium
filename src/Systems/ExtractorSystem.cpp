#include "../../include/Systems/ExtractorSystem.h"

#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/ConveyorSystem.h"
#include "../../include/Systems/MapSystem.h"

namespace {

    using namespace Data::WorldData;

    Data::CoreData::Vector2Int GetOutputTile(const Building& building) {
        auto edge = building.position;
        if (building.direction == Direction::EAST) {
            edge.x += building.size.x - 1;
        } else if (building.direction == Direction::SOUTH) {
            edge.y += building.size.y - 1;
        }
        return GetAdjacentPosition(edge, building.direction);
    }

} // namespace

namespace Systems::ExtractorSystem {

    void Update(Data::WorldData::Map& map) {
        for (int i = 0; i < map.extractorCount; ++i) {
            auto& extractor = map.extractors[i];
            if (extractor.targetOre == ItemType::NONE || extractor.ticksPerMine <= 0) {
                continue;
            }

            const auto* miner = BuildingSystem::GetBuilding(map, extractor.buildingId);
            if (!miner || miner->state != BuildingState::ACTIVE) {
                continue;
            }

            if (extractor.currentTick < extractor.ticksPerMine) {
                ++extractor.currentTick;
                if (extractor.currentTick < extractor.ticksPerMine) {
                    continue;
                }
            }

            const auto* tile = MapSystem::GetTile(map, GetOutputTile(*miner));
            const auto* output = tile && tile->buildingId != BuildingSystem::INVALID_BUILDING_ID
                ? BuildingSystem::GetBuilding(map, tile->buildingId)
                : nullptr;
            if (!output || output->state != BuildingState::ACTIVE || output->conveyorIndex < 0) {
                continue;
            }

            auto& conveyor = map.conveyors[output->conveyorIndex];
            if (conveyor.inputDirection == GetOppositeDirection(miner->direction) &&
                ConveyorSystem::PushItem(conveyor, {extractor.targetOre})) {
                extractor.currentTick = 0;
            }
        }
    }

} // namespace Systems::ExtractorSystem
