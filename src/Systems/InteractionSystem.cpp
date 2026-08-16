#include "../../include/Systems/InteractionSystem.h"

#include <cmath>
#include <iostream>

#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/MapSystem.h"

namespace {

    constexpr int MINE_RANGE = 2;
    constexpr int BUILD_RANGE = 3;
    constexpr int MINE_DURATION = 60;

    bool IsWithinInteractionRange(
        Data::CoreData::Vector2Int playerTile,
        Data::CoreData::Vector2Int targetTile,
        int maxRange) {

        return std::abs(playerTile.x - targetTile.x) <= maxRange &&
               std::abs(playerTile.y - targetTile.y) <= maxRange;
    }

    Data::WorldData::Direction GetOppositeDirection(
        Data::WorldData::Direction direction) {

        switch (direction) {
            case Data::WorldData::Direction::NORTH: return Data::WorldData::Direction::SOUTH;
            case Data::WorldData::Direction::EAST:  return Data::WorldData::Direction::WEST;
            case Data::WorldData::Direction::SOUTH: return Data::WorldData::Direction::NORTH;
            case Data::WorldData::Direction::WEST:  return Data::WorldData::Direction::EAST;
        }

        return Data::WorldData::Direction::NORTH;
    }

    void PlaceConveyorLine(
        Data::EntityData::Player& player,
        Data::WorldData::Map& map,
        const Data::EntityData::PlayerAction& action) {

        const bool isHorizontal =
            action.direction == Data::WorldData::Direction::EAST ||
            action.direction == Data::WorldData::Direction::WEST;

        const int length = isHorizontal
            ? std::abs(action.targetPos.x - action.startPos.x)
            : std::abs(action.targetPos.y - action.startPos.y);

        const int step =
            action.direction == Data::WorldData::Direction::EAST ||
            action.direction == Data::WorldData::Direction::SOUTH
            ? 1
            : -1;

        const auto playerTile = Systems::MapSystem::PixelToTile(
            player.position.x,
            player.position.y
        );

        for (int offset = 0; offset <= length; ++offset) {
            const Data::CoreData::Vector2Int position = isHorizontal
                ? Data::CoreData::Vector2Int{action.startPos.x + offset * step, action.startPos.y}
                : Data::CoreData::Vector2Int{action.startPos.x, action.startPos.y + offset * step};

            if (!IsWithinInteractionRange(playerTile, position, BUILD_RANGE)) {
                continue;
            }

            const auto chunkPos = Systems::MapSystem::WorldToChunk(position);

            if (!Systems::MapSystem::IsInsideWorld(map, chunkPos)) {
                continue;
            }

            auto* tile = Systems::MapSystem::GetOrCreateTile(map, position);

            if (!tile) {
                continue;
            }

            if (tile->buildingId != -1) {
                auto* building = Systems::BuildingSystem::GetBuilding(map, tile->buildingId);

                if (building &&
                    building->type == Data::WorldData::BuildingType::CONVEYOR_BELT) {

                    if (offset == 0) {
                        Systems::BuildingSystem::SetConveyorOutputDirection(
                            map,
                            building->id,
                            action.direction
                        );
                    } else if (offset == length) {
                        Systems::BuildingSystem::SetConveyorInputDirection(
                            map,
                            building->id,
                            GetOppositeDirection(action.direction)
                        );
                    }
                }

                continue;
            }

            Systems::BuildingSystem::CreateBuilding(
                map,
                Data::WorldData::BuildingType::CONVEYOR_BELT,
                position,
                action.direction
            );
        }
    }

} // namespace

namespace Systems::InteractionSystem {

    void ExecuteActionOnServer(
        Data::EntityData::Player& player,
        Data::WorldData::Map& map,
        const Data::EntityData::PlayerAction& action) {

        if (action.type == Data::EntityData::ActionType::PLACE_CONVEYOR_LINE) {
            PlaceConveyorLine(player, map, action);
            return;
        }

        const auto targetTile = action.targetPos;
        const auto chunkPos = Systems::MapSystem::WorldToChunk(targetTile);

        if (!Systems::MapSystem::IsInsideWorld(map, chunkPos)) {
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

        auto* tile = Systems::MapSystem::GetOrCreateTile(map, targetTile);

        if (!tile) {
            return;
        }

        switch (action.type) {

            case Data::EntityData::ActionType::MINE_ORE: {

                if (!IsWithinInteractionRange(playerTile, targetTile, MINE_RANGE)) {
                    return;
                }

                if (tile->ore == Data::WorldData::ItemType::NONE) {
                    return;
                }

                player.actionTimer++;

                if (player.actionTimer < MINE_DURATION) {
                    return;
                }

                player.actionTimer = 0;

                bool found = false;

                for (auto& slot : player.inventory) {
                    if (slot.type == tile->ore) {
                        slot.amount++;
                        found = true;
                        break;
                    }
                }

                if (!found &&
                    player.inventory.size() < static_cast<size_t>(player.maxSlots)) {

                    player.inventory.push_back({
                        .type = tile->ore,
                        .amount = 1
                    });
                }

                // TODO: Remove ore from the world once resource depletion is implemented.

                std::cout << "Ore mined." << std::endl;

                break;
            }

            case Data::EntityData::ActionType::BUILD: {

                if (!IsWithinInteractionRange(playerTile, targetTile, BUILD_RANGE)) {
                    return;
                }

                if (tile->buildingId != -1) {
                    std::cout << "A building already exists here." << std::endl;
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

            case Data::EntityData::ActionType::TRANSFER_BASE: {

                std::cout << "TRANSFER_BASE is not implemented yet." << std::endl;

                break;
            }

            default:
                break;
        }
    }

} // namespace Systems::InteractionSystem
