#include "../../include/Systems/ExtractorSystem.h"

#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/ConveyorSystem.h"
#include "../../include/Systems/PowerSystem.h"

namespace Systems::ExtractorSystem {

    using namespace Data::WorldData;

    void Update(Data::WorldData::Map& map) {
        for (int i = 0; i < map.extractorCount; ++i) {
            auto& extractor = map.extractors[i];
            if (extractor.targetOre == ItemType::NONE || extractor.ticksPerMine <= 0) {
                continue;
            }

            const auto* miner = BuildingSystem::GetBuilding(map, extractor.buildingId);
            if (!miner || miner->state != BuildingState::ACTIVE || !PowerSystem::HasPower(map, *miner)) {
                continue;
            }

            if (extractor.currentTick < extractor.ticksPerMine) {
                ++extractor.currentTick;
                if (extractor.currentTick < extractor.ticksPerMine) {
                    continue;
                }
            }

            if (ConveyorSystem::PushMachineOutput(map, *miner, {extractor.targetOre}, extractor.nextOutputPort)) {
                extractor.currentTick = 0;
            }
        }
    }

} // namespace Systems::ExtractorSystem
