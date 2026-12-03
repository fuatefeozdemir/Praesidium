#include "../../include/Systems/PlayerSystem.h"

#include <cmath>

#include "raylib.h"

#include "../../include/Data/EntityData/ActionData.h"
#include "../../include/Data/WorldData/MapData.h"
#include "../../include/Engine/Config/WorldConfig.h"
#include "../../include/Systems/BuildingMenuSystem.h"
#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/CameraSystem.h"
#include "../../include/Systems/InteractionSystem.h"
#include "../../include/Systems/MapSystem.h"
#include "../../include/Systems/PowerSystem.h"

namespace {

    constexpr int TICKS_PER_SECOND = 60;

    Data::WorldData::Direction GetDirection(float dx, float dy) {
        using Data::WorldData::Direction;
        if (dx == 0.0f && dy == 0.0f) {
            return Direction::NORTH;
        }
        if (std::abs(dx) >= std::abs(dy)) {
            return dx > 0.0f ? Direction::EAST : Direction::WEST;
        }
        return dy > 0.0f ? Direction::SOUTH : Direction::NORTH;
    }

    Data::WorldData::Direction GetTileEdgeDirection(Vector2 mouse, Data::CoreData::Vector2Int tile) {
        constexpr float tileSize = Engine::Config::TILE_SIZE;
        return GetDirection(mouse.x - (tile.x + 0.5f) * tileSize,
                            mouse.y - (tile.y + 0.5f) * tileSize);
    }

} // namespace

namespace Systems::PlayerSystem {

    void Update(Data::CoreData::GameContext* context) {

        // Shortcuts
        using Data::CoreData::Control;
        const auto& settings = context->settings;
        auto& player = context->player;
        auto& map = context->worldMap;
        auto* uiState = &context->buildingMenu;
        auto* conveyorPreview = &uiState->conveyorPreview;
        auto& buildingPreview = uiState->buildingPreview;
        auto& wiring = uiState->wiring;
        buildingPreview.isVisible = false;
        wiring.hoverId = Systems::BuildingSystem::INVALID_BUILDING_ID;
        wiring.canToggle = false;
        if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            wiring.clickConsumed = false;
        }

        bool isMoving = false;
        const int moveStep = player.speed / TICKS_PER_SECOND;

        // Movement
        if (IsKeyDown(settings.Key(Control::MOVE_UP))) {
            player.position.y -= moveStep;
            isMoving = true;
        }

        if (IsKeyDown(settings.Key(Control::MOVE_DOWN))) {
            player.position.y += moveStep;
            isMoving = true;
        }

        if (IsKeyDown(settings.Key(Control::MOVE_LEFT))) {
            player.position.x -= moveStep;
            isMoving = true;
        }

        if (IsKeyDown(settings.Key(Control::MOVE_RIGHT))) {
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
            static_cast<int>(std::floor(worldMouse.x)),
            static_cast<int>(std::floor(worldMouse.y))
        );

        // Consume UI input
        if (Systems::BuildingMenuSystem::Update(uiState)) {
            *conveyorPreview = {};
            player.actionTimer = 0;
            return;
        }

        if (wiring.isSelected) {
            namespace Buildings = Systems::BuildingSystem;
            if (!Buildings::GetBuilding(map, wiring.startId)) {
                wiring.startId = Buildings::INVALID_BUILDING_ID;
            }
            const auto* target = Systems::InteractionSystem::FindReachablePowerNode(
                player, map, requestedAction.targetPos);
            if (target) {
                wiring.hoverId = target->id;
                wiring.canToggle = wiring.startId != Buildings::INVALID_BUILDING_ID &&
                    Systems::PowerSystem::CanToggleCable(map, wiring.startId, target->id);
            }

            if (!wiring.clickConsumed && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                wiring.clickConsumed = true;
                if (target && wiring.canToggle) {
                    requestedAction.type = Data::EntityData::ActionType::TOGGLE_POWER_CABLE;
                    requestedAction.cableStartId = wiring.startId;
                    Systems::InteractionSystem::ExecuteActionOnServer(player, map, requestedAction);
                    wiring.startId = Buildings::INVALID_BUILDING_ID;
                } else if (target && (wiring.startId == Buildings::INVALID_BUILDING_ID || wiring.startId == target->id)) {
                    wiring.startId = wiring.startId == target->id ? Buildings::INVALID_BUILDING_ID : target->id;
                }
            }
            player.actionTimer = 0;
            return;
        }

        const bool isBuildMode =
            uiState->selectedBuilding != Data::WorldData::BuildingType::NONE;

        const bool conveyorSelected = uiState->selectedBuilding == Data::WorldData::BuildingType::CONVEYOR_BELT;
        if (!conveyorSelected) {
            *conveyorPreview = {};
        }

        if (isBuildMode && !conveyorSelected) {
            if (Data::WorldData::IsConveyorJunction(uiState->selectedBuilding)) {
                requestedAction.direction = GetTileEdgeDirection(worldMouse, requestedAction.targetPos);
            }
            buildingPreview = {
                .tile = requestedAction.targetPos,
                .isVisible = true,
                .canPlace = Systems::InteractionSystem::CanBuildAt(
                    player, map, uiState->selectedBuilding, requestedAction.targetPos),
                .direction = requestedAction.direction
            };
        }

        if (conveyorSelected) {
            const auto hoverDirection = GetTileEdgeDirection(worldMouse, requestedAction.targetPos);
            if (!conveyorPreview->isDragging && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                conveyorPreview->isDragging = true;
                conveyorPreview->isAxisLocked = false;
                conveyorPreview->startTile = requestedAction.targetPos;
                conveyorPreview->direction = hoverDirection;
                player.state = Data::EntityData::PlayerActionState::BUILDING;
            }

            if (conveyorPreview->isDragging && !conveyorPreview->isAxisLocked &&
                requestedAction.targetPos != conveyorPreview->startTile) {
                conveyorPreview->direction = GetDirection(
                    static_cast<float>(requestedAction.targetPos.x - conveyorPreview->startTile.x),
                    static_cast<float>(requestedAction.targetPos.y - conveyorPreview->startTile.y));
                conveyorPreview->isAxisLocked = true;
            }

            requestedAction.type = Data::EntityData::ActionType::PLACE_CONVEYOR_LINE;
            requestedAction.startPos = conveyorPreview->isDragging
                ? conveyorPreview->startTile : requestedAction.targetPos;
            requestedAction.direction = conveyorPreview->isDragging
                ? conveyorPreview->direction : hoverDirection;

            if (conveyorPreview->isDragging && !IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                Systems::InteractionSystem::ExecuteActionOnServer(player, map, requestedAction);
                conveyorPreview->isDragging = false;
                player.state = Data::EntityData::PlayerActionState::IDLE;
                requestedAction.startPos = requestedAction.targetPos;
                requestedAction.direction = hoverDirection;
            }
            conveyorPreview->plan = Systems::InteractionSystem::PlanConveyorPlacement(
                player, map, requestedAction);
            return;
        }

        if (isBuildMode && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {

            requestedAction.type = Data::EntityData::ActionType::BUILD;
            requestedAction.buildType = uiState->selectedBuilding;

        } else if (!isBuildMode && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {

            requestedAction.type = Data::EntityData::ActionType::MINE_ORE;

        } else if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON) && !isBuildMode) {

            requestedAction.type = Data::EntityData::ActionType::DEMOLISH;

        } else if (!isBuildMode && IsKeyPressed(settings.Key(Control::LOAD_INPUTS))) {

            requestedAction.type = Data::EntityData::ActionType::LOAD_BUILDING_INPUTS;

        } else if (!isBuildMode && IsKeyPressed(settings.Key(Control::TAKE_OUTPUT))) {

            requestedAction.type = Data::EntityData::ActionType::TAKE_BURNER_OUTPUT;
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
