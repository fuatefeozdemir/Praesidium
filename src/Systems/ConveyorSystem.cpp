#include "../../include/Systems/ConveyorSystem.h"
#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/MapSystem.h"
#include <algorithm>

namespace {

    using namespace Data::WorldData;

    struct OutputPort {
        Data::CoreData::Vector2Int beltTile;
        Direction beltInput;
    };

    OutputPort GetOutputPort(const Building& building, int index) {
        const auto [left, top] = building.position;
        const auto [width, height] = building.size;
        const int right = left + width - 1;
        const int bottom = top + height - 1;

        // Visit the perimeter clockwise, starting at the north-west edge.
        if (index < width) {
            return {{left + index, top - 1}, Direction::SOUTH};
        }
        index -= width;
        if (index < height) {
            return {{right + 1, top + index}, Direction::WEST};
        }
        index -= height;
        if (index < width) {
            return {{right - index, bottom + 1}, Direction::NORTH};
        }
        return {{left - 1, bottom - (index - width)}, Direction::EAST};
    }

    ConveyorComponent* GetActiveConveyorAt(Map& map, Data::CoreData::Vector2Int position) {
        const auto* tile = Systems::MapSystem::GetTile(map, position);
        if (!tile || tile->buildingId == Systems::BuildingSystem::INVALID_BUILDING_ID) {
            return nullptr;
        }

        const auto* belt = Systems::BuildingSystem::GetBuilding(map, tile->buildingId);
        if (!belt || belt->state != BuildingState::ACTIVE || belt->conveyorIndex < 0) {
            return nullptr;
        }
        return &map.conveyors[belt->conveyorIndex];
    }

    void RemoveFrontItem(ConveyorComponent& conveyor) {
        --conveyor.itemCount;
        conveyor.items[conveyor.itemCount] = {};
    }

    bool TryInjectItem(ConveyorComponent& conveyor, const Item& item, uint16_t carryOverProgress) {
        if (!Systems::ConveyorSystem::CanAcceptItem(conveyor)) {
            return false;
        }

        uint16_t startingProgress = carryOverProgress;

        // Prevent item clipping: Ensure physical distance from the item ahead.
        if (conveyor.itemCount > 0) {
            int maxAllowed = static_cast<int>(conveyor.items[0].progress) - CONVEYOR_ITEM_SPACING;
            if (startingProgress > maxAllowed) {
                startingProgress = static_cast<uint16_t>(std::max(0, maxAllowed));
            }
        }

        for (int i = conveyor.itemCount; i > 0; --i) {
            conveyor.items[i] = conveyor.items[i - 1];
        }

        conveyor.items[0].item = item;
        conveyor.items[0].progress = startingProgress;
        conveyor.itemCount++;

        return true;
    }

    void AdvanceItems(ConveyorComponent& conveyor) {
        for (int i = conveyor.itemCount - 1; i >= 0; --i) {

            if (i == conveyor.itemCount - 1) {
                if (conveyor.items[i].progress >= CONVEYOR_PROGRESS_PER_TILE) {
                    continue;
                }
                conveyor.items[i].progress += conveyor.speedPerTick;
            }
            else {
                int maxAllowed = std::max(0, static_cast<int>(conveyor.items[i + 1].progress) - CONVEYOR_ITEM_SPACING);
                int newProgress = static_cast<int>(conveyor.items[i].progress) + conveyor.speedPerTick;

                if (newProgress > maxAllowed) {
                    newProgress = maxAllowed;
                }

                if (newProgress < conveyor.items[i].progress) {
                    newProgress = conveyor.items[i].progress;
                }

                conveyor.items[i].progress = static_cast<uint16_t>(newProgress);
            }
        }
    }

    bool TryInsertInventoryInput(Map& map, const Building& target, ItemType type) {
        if (target.inventoryIndex < 0 || type == ItemType::NONE) {
            return false;
        }

        const auto& definition = *GetBuildingDefinition(target.type);
        auto& inventory = map.inventories[target.inventoryIndex];
        if (definition.storageCapacity > 0) {
            if ((type != ItemType::IRON_INGOT && type != ItemType::COPPER_INGOT) ||
                inventory.GetStoredItemCount() >= definition.storageCapacity) {
                return false;
            }
        } else {
            const auto& capacity = definition.conveyorInputCapacity;
            if (type != capacity.type || inventory.items[static_cast<int>(type)] >= capacity.amount) {
                return false;
            }
        }

        ++inventory.items[static_cast<int>(type)];
        return true;
    }

    void ProcessTransfers(ConveyorComponent& conveyor, Map& map) {
        if (conveyor.itemCount == 0) {
            return;
        }

        const int frontIndex = conveyor.itemCount - 1;
        ConveyorItem& frontItem = conveyor.items[frontIndex];

        if (frontItem.progress >= CONVEYOR_PROGRESS_PER_TILE) {

            if (conveyor.nextBuildingId == -1) {
                return;
            }

            Building* nextBuilding = Systems::BuildingSystem::GetBuilding(map, conveyor.nextBuildingId);

            if (!nextBuilding || nextBuilding->state != BuildingState::ACTIVE) {
                return;
            }

            bool transferSuccessful = false;

            switch (nextBuilding->type) {
                case BuildingType::CONVEYOR_BELT: {
                    if (nextBuilding->conveyorIndex != -1) {
                        ConveyorComponent& nextConveyor = map.conveyors[nextBuilding->conveyorIndex];
                        uint16_t carryOverProgress = frontItem.progress - CONVEYOR_PROGRESS_PER_TILE;
                        transferSuccessful = TryInjectItem(nextConveyor, frontItem.item, carryOverProgress);
                    }
                    break;
                }
                case BuildingType::FURNACE:
                case BuildingType::STORAGE: {
                    transferSuccessful = TryInsertInventoryInput(map, *nextBuilding, frontItem.item.type);
                    break;
                }
                case BuildingType::COAL_GENERATOR: {
                    // TODO: Implement Machine/Inventory insertion logic
                    break;
                }
                default:
                    break;
            }

            if (transferSuccessful) {
                RemoveFrontItem(conveyor);
            }
        }
    }

    void ProcessJunction(Map& map, JunctionComponent& junction) {
        const auto* building = Systems::BuildingSystem::GetBuilding(map, junction.buildingId);
        if (!building || building->state != BuildingState::ACTIVE) {
            return;
        }

        const auto ports = GetJunctionPorts(building->type, building->direction);
        for (int offset = 0; offset < ports.inputCount; ++offset) {
            const int inputIndex = (junction.nextPort + offset) % ports.inputCount;
            auto* input = GetActiveConveyorAt(map, GetAdjacentPosition(building->position, ports.inputs[inputIndex]));
            if (!input || input->nextBuildingId != building->id || input->itemCount == 0) {
                continue;
            }
            const auto& front = input->items[input->itemCount - 1];
            if (front.progress < CONVEYOR_PROGRESS_PER_TILE) {
                continue;
            }

            for (int outputOffset = 0; outputOffset < ports.outputCount; ++outputOffset) {
                const int outputIndex = (junction.nextPort + outputOffset) % ports.outputCount;
                auto* output = GetActiveConveyorAt(map, GetAdjacentPosition(building->position, ports.outputs[outputIndex]));
                if (!output || output->previousBuildingId != building->id) {
                    continue;
                }
                if (Systems::ConveyorSystem::PushItem(*output, front.item)) {
                    RemoveFrontItem(*input);
                    junction.nextPort = ports.inputCount == 2 ? 1 - inputIndex : 1 - outputIndex;
                    return;
                }
            }
            return;
        }
    }

} // namespace

namespace Systems::ConveyorSystem {

    using namespace Data::WorldData;

    bool PushMachineOutput(Map& map, const Building& building, const Item& item, int& nextPort) {
        const int portCount = 2 * (building.size.x + building.size.y);
        for (int offset = 0; offset < portCount; ++offset) {
            const int index = (nextPort + offset) % portCount;
            const auto port = GetOutputPort(building, index);
            auto* conveyor = GetActiveConveyorAt(map, port.beltTile);
            if (conveyor && conveyor->inputDirection == port.beltInput && PushItem(*conveyor, item)) {
                nextPort = (index + 1) % portCount;
                return true;
            }
        }
        return false;
    }

    void Update(Map& map) {
        for (int i = 0; i < map.conveyorCount; ++i) {
            AdvanceItems(map.conveyors[i]);
        }

        for (int i = 0; i < map.conveyorCount; ++i) {
            ProcessTransfers(map.conveyors[i], map);
        }
        for (int i = 0; i < map.junctionCount; ++i) {
            ProcessJunction(map, map.junctions[i]);
        }
    }

    bool CanAcceptItem(const ConveyorComponent& conveyor) {
        if (conveyor.itemCount >= MAX_CONVEYOR_ITEMS) {
            return false;
        }

        if (conveyor.itemCount > 0 && conveyor.items[0].progress < CONVEYOR_ITEM_SPACING) {
            return false;
        }

        return true;
    }

    bool PushItem(ConveyorComponent& conveyor, const Item& item) {
        return TryInjectItem(conveyor, item, 0);
    }

} // namespace Systems::ConveyorSystem
