#include "../../include/Systems/PlayerSystem.h"

#include <algorithm>
#include <cstdlib>

#include "raylib.h"

#include "../../include/Data/EntityData/ActionData.h"
#include "../../include/Data/WorldData/MapData.h"
#include "../../include/Systems/BuildingMenuSystem.h"
#include "../../include/Systems/CameraSystem.h"
#include "../../include/Systems/InteractionSystem.h"
#include "../../include/Systems/MapSystem.h"

namespace {

    constexpr int TICKS_PER_SECOND = 60;

    Data::WorldData::Direction GetDragDirection(
        Data::CoreData::Vector2Int start,
        Data::CoreData::Vector2Int end) {

        const int deltaX = end.x - start.x;
        const int deltaY = end.y - start.y;

        if (std::abs(deltaX) >= std::abs(deltaY)) {
            return deltaX >= 0
                ? Data::WorldData::Direction::EAST
                : Data::WorldData::Direction::WEST;
        }

        return deltaY >= 0
            ? Data::WorldData::Direction::SOUTH
            : Data::WorldData::Direction::NORTH;
    }

} // namespace

namespace Systems::PlayerSystem {

    void Update(Data::CoreData::GameContext* context) {

        // Shortcuts
        auto& player = context->player;
        auto& map = context->worldMap;
        auto* uiState = &context->buildingMenu;
        auto* conveyorPreview = &uiState->conveyorPreview;
        auto& buildingPreview = uiState->buildingPreview;
        buildingPreview.isVisible = false;

        bool isMoving = false;
        const int moveStep = player.speed / TICKS_PER_SECOND;

        // Movement
        if (IsKeyDown(KEY_W)) {
            player.position.y -= moveStep;
            isMoving = true;
        }

        if (IsKeyDown(KEY_S)) {
            player.position.y += moveStep;
            isMoving = true;
        }

        if (IsKeyDown(KEY_A)) {
            player.position.x -= moveStep;
            isMoving = true;
        }

        if (IsKeyDown(KEY_D)) {
            player.position.x += moveStep;
            isMoving = true;
        }

        if (isMoving) {
            player.state = Data::EntityData::PlayerActionState::MOVING;
        } else if (player.state != Data::EntityData::PlayerActionState::BUILDING) {
            player.state = Data::EntityData::PlayerActionState::IDLE;
        }

        // Player actions
        const Vector2 worldMouse = Systems::CameraSystem::GetWorldMousePosition();

        Data::EntityData::PlayerAction requestedAction{};
        requestedAction.type = Data::EntityData::ActionType::NONE;

        // TODO: Replace with the actual player ID when multiplayer is implemented.
        requestedAction.playerID = 1;

        requestedAction.targetPos = Systems::MapSystem::PixelToTile(
            static_cast<int>(worldMouse.x),
            static_cast<int>(worldMouse.y)
        );

        // Consume UI input
        if (Systems::BuildingMenuSystem::Update(uiState)) {
            conveyorPreview->isActive = false;
            player.actionTimer = 0;
            return;
        }

        const bool isBuildMode =
            uiState->selectedBuilding != Data::WorldData::BuildingType::NONE;

        if (!isBuildMode) {
            conveyorPreview->isActive = false;
        }

        if (isBuildMode && uiState->selectedBuilding != Data::WorldData::BuildingType::CONVEYOR_BELT) {
            buildingPreview = {
                .tile = requestedAction.targetPos,
                .isVisible = true,
                .canPlace = Systems::InteractionSystem::CanBuildAt(
                    player, map, uiState->selectedBuilding, requestedAction.targetPos)
            };
        }

        if (isBuildMode &&
            uiState->selectedBuilding == Data::WorldData::BuildingType::CONVEYOR_BELT) {

            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                conveyorPreview->isActive = true;
                conveyorPreview->isDirectionLocked = false;
                conveyorPreview->startTile = requestedAction.targetPos;
                conveyorPreview->endTile = requestedAction.targetPos;
                player.state = Data::EntityData::PlayerActionState::BUILDING;
                return;
            }

            if (conveyorPreview->isActive && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                if (!conveyorPreview->isDirectionLocked &&
                    requestedAction.targetPos != conveyorPreview->startTile) {

                    conveyorPreview->direction = GetDragDirection(
                        conveyorPreview->startTile,
                        requestedAction.targetPos
                    );
                    conveyorPreview->isDirectionLocked = true;
                }

                if (conveyorPreview->isDirectionLocked) {
                    switch (conveyorPreview->direction) {
                        case Data::WorldData::Direction::EAST:
                            conveyorPreview->endTile = {
                                std::max(conveyorPreview->startTile.x, requestedAction.targetPos.x),
                                conveyorPreview->startTile.y
                            };
                            break;
                        case Data::WorldData::Direction::WEST:
                            conveyorPreview->endTile = {
                                std::min(conveyorPreview->startTile.x, requestedAction.targetPos.x),
                                conveyorPreview->startTile.y
                            };
                            break;
                        case Data::WorldData::Direction::SOUTH:
                            conveyorPreview->endTile = {
                                conveyorPreview->startTile.x,
                                std::max(conveyorPreview->startTile.y, requestedAction.targetPos.y)
                            };
                            break;
                        case Data::WorldData::Direction::NORTH:
                            conveyorPreview->endTile = {
                                conveyorPreview->startTile.x,
                                std::min(conveyorPreview->startTile.y, requestedAction.targetPos.y)
                            };
                            break;
                    }
                }
                return;
            }

            if (conveyorPreview->isActive && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                Data::EntityData::PlayerAction conveyorLineAction{};
                conveyorLineAction.playerID = 1;
                conveyorLineAction.type = Data::EntityData::ActionType::PLACE_CONVEYOR_LINE;
                conveyorLineAction.startPos = conveyorPreview->startTile;
                conveyorLineAction.targetPos = conveyorPreview->endTile;
                conveyorLineAction.direction = conveyorPreview->direction;

                Systems::InteractionSystem::ExecuteActionOnServer(
                    player,
                    map,
                    conveyorLineAction
                );
                conveyorPreview->isActive = false;
                player.state = Data::EntityData::PlayerActionState::IDLE;
                return;
            }
        }

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {

            if (isBuildMode) {
                requestedAction.type = Data::EntityData::ActionType::BUILD;
                requestedAction.buildType = uiState->selectedBuilding;
            } else {
                requestedAction.type = Data::EntityData::ActionType::MINE_ORE;
            }

        } else if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON) && !isBuildMode) {

            requestedAction.type = Data::EntityData::ActionType::DEMOLISH;

        } else if (IsKeyPressed(KEY_E)) {

            requestedAction.type = Data::EntityData::ActionType::TRANSFER_BASE;

            requestedAction.targetPos = Systems::MapSystem::PixelToTile(
                player.position.x,
                player.position.y
            );
        }

        if (requestedAction.type == Data::EntityData::ActionType::NONE) {
            player.actionTimer = 0;
            return;
        }

        Systems::InteractionSystem::ExecuteActionOnServer(
            player,
            map,
            requestedAction
        );
        if (buildingPreview.isVisible) {
            buildingPreview.canPlace = Systems::InteractionSystem::CanBuildAt(
                player, map, uiState->selectedBuilding, requestedAction.targetPos);
        }
    }

} // namespace Systems::PlayerSystem
