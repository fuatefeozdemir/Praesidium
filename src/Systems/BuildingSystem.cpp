#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/MapSystem.h"

namespace {

    constexpr int INVALID_BUILDING_ID = -1;
    constexpr int MINER_TICKS_PER_ORE = 60;

    // Helper template to safely swap & pop any ECS component and update the owner's index.
    template <typename T>
    void SwapAndPopComponent(
        Data::WorldData::Map& map,
        int delIdx,
        T* componentArray,
        int& count,
        int Data::WorldData::Building::* indexField) {

        if (delIdx == -1) return;

        int lastIdx = count - 1;
        componentArray[delIdx] = componentArray[lastIdx];
        componentArray[lastIdx] = {}; // Clear ghost data
        count--;

        if (delIdx != lastIdx) {
            auto* owner = Systems::BuildingSystem::GetBuilding(map, componentArray[delIdx].buildingId);
            if (owner) {
                owner->*indexField = delIdx;
            }
        }
    }

    Data::WorldData::ItemType FindOre(
        Data::WorldData::Map& map,
        Data::CoreData::Vector2Int position,
        Data::CoreData::Vector2Int size) {

        for (int y = 0; y < size.y; ++y) {
            for (int x = 0; x < size.x; ++x) {
                const auto* tile = Systems::MapSystem::GetTile(
                    map, {position.x + x, position.y + y});
                if (tile && tile->ore != Data::WorldData::ItemType::NONE) {
                    return tile->ore;
                }
            }
        }

        return Data::WorldData::ItemType::NONE;
    }

    void DisconnectConveyor(
        Data::WorldData::Map& map,
        Data::WorldData::BuildingId id) {

        for (int i = 0; i < map.conveyorCount; ++i) {
            auto& conveyor = map.conveyors[i];

            if (conveyor.nextBuildingId == id) {
                conveyor.nextBuildingId = INVALID_BUILDING_ID;
            }

            if (conveyor.previousBuildingId == id) {
                conveyor.previousBuildingId = INVALID_BUILDING_ID;
            }
        }
    }

    void ConnectInputBelt(
        Data::WorldData::Map& map,
        Data::WorldData::BuildingId targetId,
        Data::CoreData::Vector2Int edgeTile,
        Data::WorldData::Direction outward) {

        const auto* tile = Systems::MapSystem::GetTile(map, GetAdjacentPosition(edgeTile, outward));
        if (!tile || tile->buildingId == INVALID_BUILDING_ID) {
            return;
        }

        const auto* belt = Systems::BuildingSystem::GetBuilding(map, tile->buildingId);
        if (belt && belt->conveyorIndex >= 0 && belt->direction == GetOppositeDirection(outward)) {
            map.conveyors[belt->conveyorIndex].nextBuildingId = targetId;
        }
    }

    void ConnectInventoryInputs(Data::WorldData::Map& map, const Data::WorldData::Building& building) {
        using Data::WorldData::Direction;

        const auto [left, top] = building.position;
        const int right = left + building.size.x - 1;
        const int bottom = top + building.size.y - 1;

        for (int x = left; x <= right; ++x) {
            ConnectInputBelt(map, building.id, {x, top}, Direction::NORTH);
            ConnectInputBelt(map, building.id, {x, bottom}, Direction::SOUTH);
        }
        for (int y = top; y <= bottom; ++y) {
            ConnectInputBelt(map, building.id, {left, y}, Direction::WEST);
            ConnectInputBelt(map, building.id, {right, y}, Direction::EAST);
        }
    }

    void ConnectJunction(Data::WorldData::Map& map, const Data::WorldData::Building& junction) {
        const auto ports = GetJunctionPorts(junction.type, junction.direction);
        for (int i = 0; i < ports.inputCount; ++i) {
            ConnectInputBelt(map, junction.id, junction.position, ports.inputs[i]);
        }
        for (int i = 0; i < ports.outputCount; ++i) {
            const auto direction = ports.outputs[i];
            const auto* tile = Systems::MapSystem::GetTile(map, GetAdjacentPosition(junction.position, direction));
            if (!tile || tile->buildingId == INVALID_BUILDING_ID) {
                continue;
            }
            const auto* belt = Systems::BuildingSystem::GetBuilding(map, tile->buildingId);
            if (belt && belt->conveyorIndex >= 0) {
                auto& conveyor = map.conveyors[belt->conveyorIndex];
                if (conveyor.inputDirection == GetOppositeDirection(direction)) {
                    conveyor.previousBuildingId = junction.id;
                }
            }
        }
    }

    void UpdateConveyorConnections(
        Data::WorldData::Map& map,
        Data::WorldData::Building& building) {

        auto& conveyor = map.conveyors[building.conveyorIndex];
        conveyor.previousBuildingId = INVALID_BUILDING_ID;
        conveyor.nextBuildingId = INVALID_BUILDING_ID;

        const auto frontPos = GetAdjacentPosition(building.position, building.direction);
        const auto backPos = GetAdjacentPosition(building.position, conveyor.inputDirection);

        // 1. Check front tile for outgoing connection
        auto* frontTile = Systems::MapSystem::GetTile(map, frontPos);
        if (frontTile && frontTile->buildingId != INVALID_BUILDING_ID && frontTile->buildingId != building.id) {

            auto* frontBuilding = Systems::BuildingSystem::GetBuilding(map, frontTile->buildingId);

            if (frontBuilding) {
                const auto* definition = GetBuildingDefinition(frontBuilding->type);
                if (definition && definition->HasConveyorInput()) {
                    conveyor.nextBuildingId = frontBuilding->id;
                } else if (IsConveyorJunction(frontBuilding->type)) {
                    const auto ports = GetJunctionPorts(frontBuilding->type, frontBuilding->direction);
                    for (int i = 0; i < ports.inputCount; ++i) {
                        if (ports.inputs[i] == GetOppositeDirection(building.direction)) {
                            conveyor.nextBuildingId = frontBuilding->id;
                            break;
                        }
                    }
                } else if (frontBuilding->conveyorIndex != -1 &&
                    map.conveyors[frontBuilding->conveyorIndex].inputDirection ==
                        GetOppositeDirection(building.direction)) {
                    conveyor.nextBuildingId = frontBuilding->id;
                    map.conveyors[frontBuilding->conveyorIndex].previousBuildingId = building.id;
                }
            }
        }

        // 2. Check back tile for incoming connection
        auto* backTile = Systems::MapSystem::GetTile(map, backPos);
        if (backTile && backTile->buildingId != INVALID_BUILDING_ID && backTile->buildingId != building.id) {

            auto* backBuilding = Systems::BuildingSystem::GetBuilding(map, backTile->buildingId);

            if (backBuilding && IsConveyorJunction(backBuilding->type)) {
                const auto ports = GetJunctionPorts(backBuilding->type, backBuilding->direction);
                for (int i = 0; i < ports.outputCount; ++i) {
                    if (ports.outputs[i] == GetOppositeDirection(conveyor.inputDirection)) {
                        conveyor.previousBuildingId = backBuilding->id;
                        break;
                    }
                }
            } else if (backBuilding &&
                backBuilding->conveyorIndex != -1 &&
                backBuilding->direction == GetOppositeDirection(conveyor.inputDirection)) {

                conveyor.previousBuildingId = backBuilding->id;
                map.conveyors[backBuilding->conveyorIndex].nextBuildingId = building.id;
            }
        }
    }

} // namespace

namespace Systems::BuildingSystem {

    Data::WorldData::Building* GetBuilding(
        Data::WorldData::Map& map,
        Data::WorldData::BuildingId id) {

        return const_cast<Data::WorldData::Building*>(
            GetBuilding(static_cast<const Data::WorldData::Map&>(map), id));
    }

    const Data::WorldData::Building* GetBuilding(
        const Data::WorldData::Map& map,
        Data::WorldData::BuildingId id) {

        for (int i = 0; i < map.buildingCount; ++i) {
            if (map.buildings[i].id == id) {
                return &map.buildings[i];
            }
        }

        return nullptr;
    }

    const Data::WorldData::Building* GetBuildingAt(
        const Data::WorldData::Map& map,
        Data::CoreData::Vector2Int position) {

        const auto* tile = MapSystem::GetTile(map, position);
        return tile && tile->buildingId != INVALID_BUILDING_ID
            ? GetBuilding(map, tile->buildingId) : nullptr;
    }

    bool CanPlaceBuilding(
        Data::WorldData::Map& map,
        const Data::WorldData::BuildingDefinition* definition,
        Data::CoreData::Vector2Int position) {

        if (!definition) return false;
        if (map.buildingCount >= Data::WorldData::MAX_BUILDINGS) return false;
        if (definition->hasHealth && map.healthCount >= Data::WorldData::MAX_BUILDINGS) return false;
        if (definition->hasInventory && map.inventoryCount >= Data::WorldData::MAX_INVENTORIES) return false;
        if (definition->hasProduction && map.productionCount >= Data::WorldData::MAX_PRODUCTIONS) return false;
        if (definition->hasExtractor && map.extractorCount >= Data::WorldData::MAX_EXTRACTORS) return false;
        if (definition->hasPowerProducer && map.powerProducerCount >= Data::WorldData::MAX_POWER_COMPONENTS) return false;
        if (definition->hasPowerConsumer && map.powerConsumerCount >= Data::WorldData::MAX_POWER_COMPONENTS) return false;
        if (definition->hasConveyor && map.conveyorCount >= Data::WorldData::MAX_CONVEYORS) return false;
        if (definition->hasJunction && map.junctionCount >= Data::WorldData::MAX_JUNCTIONS) return false;

        for (int y = 0; y < definition->defaultSize.y; ++y) {

            for (int x = 0; x < definition->defaultSize.x; ++x) {

                Data::CoreData::Vector2Int worldPos{
                    position.x + x,
                    position.y + y
                };

                const auto chunkPos = MapSystem::WorldToChunk(worldPos);

                if (!MapSystem::IsInsideWorld(map, chunkPos)) {
                    return false;
                }

                auto* tile = MapSystem::GetTile(map, worldPos);

                if (tile && tile->buildingId != INVALID_BUILDING_ID) {
                    return false;
                }
            }
        }

        return definition->type != Data::WorldData::BuildingType::MINER ||
            FindOre(map, position, definition->defaultSize) != Data::WorldData::ItemType::NONE;
    }

    Data::WorldData::BuildingId CreateBuilding(
        Data::WorldData::Map& map,
        Data::WorldData::BuildingType type,
        Data::CoreData::Vector2Int position,
        Data::WorldData::Direction direction) {

        const auto* definition = Data::WorldData::GetBuildingDefinition(type);

        if (!CanPlaceBuilding(map, definition, position)) return INVALID_BUILDING_ID;

        const Data::WorldData::BuildingId newId = map.nextBuildingId++;
        const int buildingIndex = map.buildingCount++;
        auto& newBuilding = map.buildings[buildingIndex];

        newBuilding = {}; // Ensure clean state
        newBuilding.id = newId;
        newBuilding.type = type;
        newBuilding.position = position;
        newBuilding.size = definition->defaultSize;
        newBuilding.direction = direction;
        newBuilding.state = Data::WorldData::BuildingState::ACTIVE;

        newBuilding.healthIndex = -1;
        newBuilding.inventoryIndex = -1;
        newBuilding.productionIndex = -1;
        newBuilding.extractorIndex = -1;
        newBuilding.powerProducerIndex = -1;
        newBuilding.powerConsumerIndex = -1;
        newBuilding.conveyorIndex = -1;
        newBuilding.junctionIndex = -1;

        if (definition->hasHealth) {
            const int componentIndex = map.healthCount++;
            map.healths[componentIndex] = {};
            map.healths[componentIndex].buildingId = newId;
            map.healths[componentIndex].currentHealth = definition->baseHealth;
            newBuilding.healthIndex = componentIndex;
        }

        if (definition->hasInventory) {
            const int componentIndex = map.inventoryCount++;
            map.inventories[componentIndex] = {};
            map.inventories[componentIndex].buildingId = newId;
            newBuilding.inventoryIndex = componentIndex;
        }

        if (definition->hasProduction) {
            const int componentIndex = map.productionCount++;
            map.productions[componentIndex] = {};
            map.productions[componentIndex].buildingId = newId;
            map.productions[componentIndex].currentRecipeId = definition->defaultRecipeId;
            newBuilding.productionIndex = componentIndex;
        }

        if (definition->hasExtractor) {
            const int componentIndex = map.extractorCount++;
            map.extractors[componentIndex] = {
                .buildingId = newId,
                .targetOre = FindOre(map, position, definition->defaultSize),
                .ticksPerMine = MINER_TICKS_PER_ORE
            };
            newBuilding.extractorIndex = componentIndex;
        }

        if (definition->hasPowerProducer) {
            const int componentIndex = map.powerProducerCount++;
            map.powerProducers[componentIndex] = {
                .buildingId = newId,
                .generationRate = definition->powerGenerationRate
            };
            newBuilding.powerProducerIndex = componentIndex;
        }

        if (definition->hasPowerConsumer) {
            const int componentIndex = map.powerConsumerCount++;
            map.powerConsumers[componentIndex] = {
                .buildingId = newId,
                .consumptionRate = definition->powerConsumptionRate
            };
            newBuilding.powerConsumerIndex = componentIndex;
        }

        if (definition->hasConveyor) {
            const int componentIndex = map.conveyorCount++;
            map.conveyors[componentIndex] = {};
            map.conveyors[componentIndex].buildingId = newId;
            map.conveyors[componentIndex].inputDirection = GetOppositeDirection(direction);
            newBuilding.conveyorIndex = componentIndex;
        }

        if (definition->hasJunction) {
            const int componentIndex = map.junctionCount++;
            map.junctions[componentIndex] = {.buildingId = newId};
            newBuilding.junctionIndex = componentIndex;
        }

        for (int y = 0; y < definition->defaultSize.y; ++y) {
            for (int x = 0; x < definition->defaultSize.x; ++x) {
                Data::CoreData::Vector2Int worldPos{position.x + x, position.y + y};
                MapSystem::SetTileBuildingID(map, worldPos, newId);
            }
        }

        if (definition->hasConveyor) {
            UpdateConveyorConnections(map, newBuilding);
        } else if (definition->hasJunction) {
            ConnectJunction(map, newBuilding);
        } else if (definition->HasConveyorInput()) {
            ConnectInventoryInputs(map, newBuilding);
        }

        return newId;
    }

    void SetConveyorDirections(
        Data::WorldData::Map& map,
        Data::WorldData::BuildingId id,
        Data::WorldData::Direction inputDirection,
        Data::WorldData::Direction outputDirection) {

        auto* building = GetBuilding(map, id);
        if (!building || building->conveyorIndex < 0 || inputDirection == outputDirection) {
            return;
        }

        auto& conveyor = map.conveyors[building->conveyorIndex];
        if (conveyor.inputDirection == inputDirection && building->direction == outputDirection) {
            return;
        }

        DisconnectConveyor(map, id);
        conveyor.inputDirection = inputDirection;
        building->direction = outputDirection;
        conveyor.layout = inputDirection == GetOppositeDirection(outputDirection)
            ? Data::WorldData::ConveyorLayout::STRAIGHT
            : Data::WorldData::ConveyorLayout::CORNER;
        UpdateConveyorConnections(map, *building);
    }

    void DestroyBuilding(
        Data::WorldData::Map& map,
        Data::WorldData::BuildingId id) {

        auto* building = GetBuilding(map, id);
        if (!building) return;

        int deletedBuildingIndex = static_cast<int>(building - map.buildings);

        if (building->type == Data::WorldData::BuildingType::POWER_POLE ||
            building->powerProducerIndex >= 0 || building->powerConsumerIndex >= 0) {
            map.powerGrid.Disconnect(id);
        }

        // Disconnect logic linkages safely (Works for both machines and belts)
        DisconnectConveyor(map, id);

        // Free up the tiles directly using building->size
        for (int y = 0; y < building->size.y; ++y) {
            for (int x = 0; x < building->size.x; ++x) {
                Data::CoreData::Vector2Int worldPos{building->position.x + x, building->position.y + y};
                MapSystem::SetTileBuildingID(map, worldPos, INVALID_BUILDING_ID);
            }
        }

        // SWAP & POP: All Components
        SwapAndPopComponent(map, building->conveyorIndex, map.conveyors, map.conveyorCount, &Data::WorldData::Building::conveyorIndex);
        SwapAndPopComponent(map, building->healthIndex, map.healths, map.healthCount, &Data::WorldData::Building::healthIndex);
        SwapAndPopComponent(map, building->inventoryIndex, map.inventories, map.inventoryCount, &Data::WorldData::Building::inventoryIndex);
        SwapAndPopComponent(map, building->productionIndex, map.productions, map.productionCount, &Data::WorldData::Building::productionIndex);
        SwapAndPopComponent(map, building->extractorIndex, map.extractors, map.extractorCount, &Data::WorldData::Building::extractorIndex);
        SwapAndPopComponent(map, building->powerProducerIndex, map.powerProducers, map.powerProducerCount, &Data::WorldData::Building::powerProducerIndex);
        SwapAndPopComponent(map, building->powerConsumerIndex, map.powerConsumers, map.powerConsumerCount, &Data::WorldData::Building::powerConsumerIndex);
        SwapAndPopComponent(map, building->junctionIndex, map.junctions, map.junctionCount, &Data::WorldData::Building::junctionIndex);

        // SWAP & POP: Main Building Array
        int lastBuildingIdx = map.buildingCount - 1;
        map.buildings[deletedBuildingIndex] = map.buildings[lastBuildingIdx];
        map.buildings[lastBuildingIdx] = {}; // Clear ghost building
        map.buildingCount--;
    }

} // namespace Systems::BuildingSystem
