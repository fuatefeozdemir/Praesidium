#include "../../include/Systems/InteractionSystem.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/MapSystem.h"
#include "../../include/Systems/PowerSystem.h"

namespace {

    constexpr int HAND_RANGE = 2;
    constexpr int BUILD_RANGE = 3;

    bool IsWithinInteractionRange(
        Data::CoreData::Vector2Int playerTile,
        Data::CoreData::Vector2Int targetTile,
        int maxRange) {

        return std::abs(playerTile.x - targetTile.x) <= maxRange &&
               std::abs(playerTile.y - targetTile.y) <= maxRange;
    }

    using namespace Data::EntityData;
    using namespace Data::WorldData;
    using Data::CoreData::Vector2Int;

    auto FindPlayerItem(Player& player, ItemType type) {
        return std::ranges::find(player.inventory, type, &InventorySlot::type);
    }

    bool HasFreeInventorySlot(const Player& player) {
        return player.maxSlots > 0 && player.inventory.size() < static_cast<std::size_t>(player.maxSlots);
    }

    void LoadMachineInput(Player& player, ItemAmount capacity, int& stored) {
        const auto slot = FindPlayerItem(player, capacity.type);
        if (slot == player.inventory.end() || stored >= capacity.amount) {
            return;
        }

        const int transferred = std::min(slot->amount, capacity.amount - stored);
        stored += transferred;
        slot->amount -= transferred;
        if (slot->amount == 0) {
            player.inventory.erase(slot);
        }
    }

    void TakeBurnerOutput(Player& player, InventoryComponent& inventory) {
        for (int i = 1; i < static_cast<int>(ItemType::MAX_ITEM_COUNT); ++i) {
            auto& count = inventory.outputItems[i];
            if (count <= 0) {
                continue;
            }

            const auto type = static_cast<ItemType>(i);
            const auto slot = FindPlayerItem(player, type);
            if (slot != player.inventory.end()) {
                slot->amount += count;
            } else if (HasFreeInventorySlot(player)) {
                player.inventory.push_back({.type = type, .amount = count});
            } else {
                continue;
            }
            count = 0;
        }
    }

    Direction GetDirectionBetween(Vector2Int from, Vector2Int to) {
        if (from.x != to.x) {
            return from.x < to.x ? Direction::EAST : Direction::WEST;
        }
        return from.y < to.y ? Direction::SOUTH : Direction::NORTH;
    }

    void AppendConveyorLeg(ConveyorPlacementPlan& plan, Vector2Int end) {
        auto position = plan.tiles.back().position;
        if (position == end) {
            return;
        }

        const auto direction = GetDirectionBetween(position, end);
        while (position != end) {
            position = GetAdjacentPosition(position, direction);
            plan.tiles.push_back({.position = position});
        }
    }

    bool ConfigureExistingBelt(PlannedConveyorTile& tile, const Building& building,
                               const ConveyorComponent& conveyor, bool hasPrevious, bool hasNext) {
        const bool hasConnectedInput = conveyor.previousBuildingId != Systems::BuildingSystem::INVALID_BUILDING_ID;
        const bool hasConnectedOutput = conveyor.nextBuildingId != Systems::BuildingSystem::INVALID_BUILDING_ID;

        tile.existingBeltId = building.id;
        if (!hasPrevious) {
            tile.inputDirection = conveyor.inputDirection;
        }
        if (!hasNext) {
            tile.outputDirection = building.direction;
        }

        if (tile.inputDirection == tile.outputDirection) {
            if (!hasPrevious && !hasConnectedInput) {
                tile.inputDirection = GetOppositeDirection(tile.outputDirection);
            } else if (!hasNext && !hasConnectedOutput) {
                tile.outputDirection = GetOppositeDirection(tile.inputDirection);
            } else {
                return false;
            }
        }

        return (!hasConnectedInput || tile.inputDirection == conveyor.inputDirection) &&
            (!hasConnectedOutput || tile.outputDirection == building.direction);
    }

    void PlaceConveyorLine(const Player& player, Map& map, const PlayerAction& action) {
        namespace Buildings = Systems::BuildingSystem;

        auto plan = Systems::InteractionSystem::PlanConveyorPlacement(player, map, action);
        if (!plan.canPlace) {
            return;
        }

        std::vector<BuildingId> created;
        created.reserve(plan.tiles.size());
        for (auto& tile : plan.tiles) {
            if (tile.existingBeltId != Buildings::INVALID_BUILDING_ID) {
                continue;
            }

            const auto id = Buildings::CreateBuilding(map, BuildingType::CONVEYOR_BELT,
                                                      tile.position, tile.outputDirection);
            if (id == Buildings::INVALID_BUILDING_ID) {
                for (auto createdId : created) {
                    Buildings::DestroyBuilding(map, createdId);
                }
                return;
            }
            created.push_back(id);
            tile.existingBeltId = id;
        }

        for (const auto& tile : plan.tiles) {
            Buildings::SetConveyorDirections(map, tile.existingBeltId,
                                            tile.inputDirection, tile.outputDirection);
        }
    }

} // namespace

namespace Systems::InteractionSystem {

    bool CanReachByHand(const Player& player, Vector2Int position) {
        const auto playerTile = MapSystem::PixelToTile(player.position.x, player.position.y);
        return IsWithinInteractionRange(playerTile, position, HAND_RANGE);
    }

    const Building* FindReachablePowerNode(const Player& player, const Map& map, Vector2Int position) {
        const auto playerTile = MapSystem::PixelToTile(player.position.x, player.position.y);
        if (!IsWithinInteractionRange(playerTile, position, BUILD_RANGE)) {
            return nullptr;
        }

        const auto* building = BuildingSystem::GetBuildingAt(map, position);
        return building && PowerSystem::IsPowerNode(*building) ? building : nullptr;
    }

    ConveyorPlacementPlan PlanConveyorPlacement(const Player& player, Map& map, const PlayerAction& action) {
        ConveyorPlacementPlan plan;
        const auto playerTile = MapSystem::PixelToTile(player.position.x, player.position.y);
        if (!IsWithinInteractionRange(playerTile, action.startPos, BUILD_RANGE) ||
            !IsWithinInteractionRange(playerTile, action.targetPos, BUILD_RANGE)) {
            plan.tiles.push_back({
                .position = action.targetPos,
                .inputDirection = GetOppositeDirection(action.direction),
                .outputDirection = action.direction
            });
            return plan;
        }

        const bool horizontalFirst = action.direction == Direction::EAST || action.direction == Direction::WEST;
        const Vector2Int corner = horizontalFirst
            ? Vector2Int{action.targetPos.x, action.startPos.y}
            : Vector2Int{action.startPos.x, action.targetPos.y};
        plan.tiles.push_back({.position = action.startPos});
        AppendConveyorLeg(plan, corner);
        AppendConveyorLeg(plan, action.targetPos);

        bool valid = true;
        int newBeltCount = 0;
        const auto* definition = GetBuildingDefinition(BuildingType::CONVEYOR_BELT);
        for (std::size_t i = 0; i < plan.tiles.size(); ++i) {
            auto& tile = plan.tiles[i];
            const bool hasPrevious = i > 0;
            const bool hasNext = i + 1 < plan.tiles.size();
            const auto outgoing = hasNext
                ? GetDirectionBetween(tile.position, plan.tiles[i + 1].position)
                : action.direction;
            const auto incoming = hasPrevious
                ? GetDirectionBetween(plan.tiles[i - 1].position, tile.position)
                : outgoing;

            tile.inputDirection = GetOppositeDirection(incoming);
            tile.outputDirection = hasNext ? outgoing : incoming;

            const auto* mapTile = MapSystem::GetTile(map, tile.position);
            if (!mapTile || mapTile->buildingId == BuildingSystem::INVALID_BUILDING_ID) {
                ++newBeltCount;
                valid = BuildingSystem::CanPlaceBuilding(map, definition, tile.position) && valid;
                continue;
            }

            const auto* building = BuildingSystem::GetBuilding(map, mapTile->buildingId);
            if (!building || building->conveyorIndex < 0) {
                valid = false;
                continue;
            }
            const auto& conveyor = map.conveyors[building->conveyorIndex];
            valid = ConfigureExistingBelt(tile, *building, conveyor, hasPrevious, hasNext) && valid;
        }

        plan.canPlace = valid &&
            newBeltCount <= MAX_BUILDINGS - map.buildingCount &&
            newBeltCount <= MAX_BUILDINGS - map.healthCount &&
            newBeltCount <= MAX_CONVEYORS - map.conveyorCount;
        return plan;
    }

    bool CanBuildAt(
        const Data::EntityData::Player& player,
        Data::WorldData::Map& map,
        Data::WorldData::BuildingType type,
        Data::CoreData::Vector2Int position) {

        const auto playerTile = MapSystem::PixelToTile(player.position.x, player.position.y);
        return IsWithinInteractionRange(playerTile, position, BUILD_RANGE) &&
            BuildingSystem::CanPlaceBuilding(map, Data::WorldData::GetBuildingDefinition(type), position);
    }

    void ExecuteActionOnServer(
        Data::EntityData::Player& player,
        Data::WorldData::Map& map,
        const Data::EntityData::PlayerAction& action) {

        const bool isMining = action.type == Data::EntityData::ActionType::MINE_ORE;
        if (!isMining) {
            player.actionTimer = 0;
        }

        if (action.type == Data::EntityData::ActionType::PLACE_CONVEYOR_LINE) {
            PlaceConveyorLine(player, map, action);
            return;
        }

        if (action.type == ActionType::TOGGLE_POWER_CABLE) {
            const auto* target = FindReachablePowerNode(player, map, action.targetPos);
            if (target) {
                PowerSystem::ToggleCable(map, action.cableStartId, target->id);
            }
            return;
        }

        if (action.type == ActionType::LOAD_BUILDING_INPUTS || action.type == ActionType::TAKE_BURNER_OUTPUT) {
            const auto* building = BuildingSystem::GetBuildingAt(map, action.targetPos);
            if (!building || building->inventoryIndex < 0 || !CanReachByHand(player, action.targetPos)) {
                return;
            }

            auto& inventory = map.inventories[building->inventoryIndex];
            const auto& definition = *GetBuildingDefinition(building->type);
            if (building->type == BuildingType::BURNER_FURNACE) {
                if (action.type == ActionType::LOAD_BUILDING_INPUTS) {
                    const auto& burner = definition.burner;
                    LoadMachineInput(player, burner.inputCapacity,
                                     inventory.items[static_cast<int>(burner.inputCapacity.type)]);
                    LoadMachineInput(player, burner.fuelCapacity, inventory.fuelCount);
                } else {
                    TakeBurnerOutput(player, inventory);
                }
            } else if (building->type == BuildingType::COAL_GENERATOR && action.type == ActionType::LOAD_BUILDING_INPUTS) {
                const auto& fuel = definition.conveyorInputCapacity;
                LoadMachineInput(player, fuel, inventory.items[static_cast<int>(fuel.type)]);
            }
            return;
        }

        const auto targetTile = action.targetPos;
        const auto chunkPos = Systems::MapSystem::WorldToChunk(targetTile);

        if (!Systems::MapSystem::IsInsideWorld(map, chunkPos)) {
            player.actionTimer = 0;
            return;
        }

        const auto playerTile =
            Systems::MapSystem::PixelToTile(player.position.x, player.position.y);

        if (player.lastTargetX != targetTile.x ||
            player.lastTargetY != targetTile.y) {

            player.actionTimer = 0;
            player.lastTargetX = targetTile.x;
            player.lastTargetY = targetTile.y;
        }

        const auto* tile = isMining
            ? MapSystem::GetTile(map, targetTile)
            : MapSystem::GetOrCreateTile(map, targetTile);

        if (!tile) {
            player.actionTimer = 0;
            return;
        }

        switch (action.type) {

            case Data::EntityData::ActionType::MINE_ORE: {
                if (!IsWithinInteractionRange(playerTile, targetTile, HAND_RANGE) ||
                    tile->ore == Data::WorldData::ItemType::NONE) {
                    player.actionTimer = 0;
                    return;
                }

                const auto slot = FindPlayerItem(player, tile->ore);
                const bool needsSlot = slot == player.inventory.end();
                if (needsSlot && !HasFreeInventorySlot(player)) {
                    player.actionTimer = 0;
                    return;
                }

                if (++player.actionTimer < Data::EntityData::MANUAL_MINING_TICKS) {
                    return;
                }

                player.actionTimer = 0;
                if (needsSlot) {
                    player.inventory.push_back({
                        .type = tile->ore,
                        .amount = 1
                    });
                } else {
                    ++slot->amount;
                }

                // TODO: Remove ore from the world once resource depletion is implemented.
                std::cout << "Ore mined." << std::endl;
                break;
            }

            case Data::EntityData::ActionType::BUILD: {

                if (!CanBuildAt(player, map, action.buildType, targetTile)) {
                    return;
                }

                const auto id = Systems::BuildingSystem::CreateBuilding(
                    map,
                    action.buildType,
                    targetTile,
                    action.direction
                );

                if (id != -1) {
                    std::cout << "Building created. ID: " << id << std::endl;
                } else {
                    std::cout << "Building placement failed." << std::endl;
                }

                break;
            }

            case Data::EntityData::ActionType::DEMOLISH: {

                if (!IsWithinInteractionRange(playerTile, targetTile, BUILD_RANGE)) {
                    return;
                }

                if (tile->buildingId == -1) {
                    return;
                }

                Systems::BuildingSystem::DestroyBuilding(map, tile->buildingId);

                std::cout << "Building destroyed." << std::endl;

                break;
            }

            default:
                break;
        }
    }

} // namespace Systems::InteractionSystem
