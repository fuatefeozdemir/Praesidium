#include "../../../include/Engine/Core/GameStates.h"

#include <algorithm>
#include <cmath>

#include "../../../include/Data/UIData/LaunchTiming.h"
#include "../../../include/Interface/UI/BuildingMenuRenderer.h"
#include "../../../include/Interface/World/ConveyorRenderer.h"
#include "../../../include/Interface/UI/MainMenuRenderer.h"
#include "../../../include/Interface/World/MapRenderer.h"
#include "../../../include/Interface/World/PlayerRenderer.h"
#include "../../../include/Systems/CameraSystem.h"
#include "../../../include/Systems/PlayerSystem.h"
#include "../../../include/Systems/ChunkSystem.h"
#include "../../../include/Systems/ConveyorSystem.h"
#include "../../../include/Systems/ExtractorSystem.h"
#include "../../../include/Systems/ProductionSystem.h"
#include "../../../include/Systems/PowerSystem.h"
#include "../../../include/Systems/MapSystem.h"
#include "../../../include/Systems/StorageSystem.h"
#include "../../../include/Systems/InteractionSystem.h"
#include "../../../include/Systems/BuildingSystem.h"

#include "raylib.h"

namespace {

    namespace LaunchTiming = Data::UIData::LaunchTiming;

    Vector2 ToVector2(const Data::CoreData::Vector2Int& position) {
        return {
            static_cast<float>(position.x),
            static_cast<float>(position.y)
        };
    }

} // namespace

namespace Engine::Core {

    // Main menu state

    void MainMenuState::Update(Data::CoreData::GameContext* context) {
        Interface::UI::MainMenuRenderer::Update(context->currentState, !context->player.name.empty());
    }

    void MainMenuState::Draw(Data::CoreData::GameContext* context) {
        ClearBackground(BLACK);
        Interface::UI::MainMenuRenderer::Draw();
    }

    void CharacterSetupState::Initialize() {
        if (IsAudioDeviceReady()) {
            releaseSound = LoadSound(ASSETS_DIR "sounds/capsule_release.wav");
            shipHum = LoadMusicStream(ASSETS_DIR "sounds/ship_hum.wav");
            if (IsMusicValid(shipHum)) {
                shipHum.looping = true;
                SetMusicVolume(shipHum, 0.28f);
            }
        }
    }

    void CharacterSetupState::Reset() {
        form = {};
        launchElapsed.reset();
        if (IsMusicValid(shipHum)) {
            PlayMusicStream(shipHum);
        }
    }

    void CharacterSetupState::Update(Data::CoreData::GameContext* context) {
        using namespace Interface::UI::CharacterSetupRenderer;
        using Data::CoreData::AppState;

        if (IsMusicValid(shipHum)) {
            UpdateMusicStream(shipHum);
        }

        if (launchElapsed) {
            const float previousElapsed = *launchElapsed;
            *launchElapsed = std::min(previousElapsed + GetFrameTime(), LaunchTiming::DURATION_SECONDS);
            if (*launchElapsed == LaunchTiming::DURATION_SECONDS || SkipLaunchRequested()) {
                if (IsSoundValid(releaseSound) && IsSoundPlaying(releaseSound)) {
                    StopSound(releaseSound);
                }
                if (IsMusicValid(shipHum)) {
                    StopMusicStream(shipHum);
                }
                *launchElapsed = LaunchTiming::DURATION_SECONDS;
                context->player.name = form.name;
                context->player.bodyColor = form.bodyColor;
                context->currentState = AppState::ACTIVE_SIMULATION;
            } else if (previousElapsed < LaunchTiming::RELEASE_SECONDS &&
                       *launchElapsed >= LaunchTiming::RELEASE_SECONDS && IsSoundValid(releaseSound)) {
                PlaySound(releaseSound);
            }
            return;
        }

        switch (UpdateForm(form)) {
            case Action::BACK:
                if (IsMusicValid(shipHum)) {
                    StopMusicStream(shipHum);
                }
                context->currentState = AppState::MAIN_MENU;
                break;
            case Action::DEPLOY:
                launchElapsed = 0;
                break;
            case Action::NONE:
                break;
        }
    }

    void CharacterSetupState::Draw(Data::CoreData::GameContext*) {
        namespace Renderer = Interface::UI::CharacterSetupRenderer;
        if (launchElapsed) {
            Renderer::DrawLaunch(form, *launchElapsed / LaunchTiming::DURATION_SECONDS);
        } else {
            Renderer::Draw(form);
        }
    }

    void CharacterSetupState::Close() {
        if (IsMusicValid(shipHum)) {
            UnloadMusicStream(shipHum);
        }
        if (IsSoundValid(releaseSound)) {
            UnloadSound(releaseSound);
        }
    }

    // Active simulation state

    void ActiveSimulationState::Update(Data::CoreData::GameContext* context) {

        Systems::PlayerSystem::Update(context);

        Systems::CameraSystem::SetTarget(
            ToVector2(context->player.position)
        );

        Systems::CameraSystem::Update();

        Systems::ChunkSystem::Update(context);
        Systems::ConveyorSystem::Update(context->worldMap);
        Systems::PowerSystem::Update(context->worldMap);
        Systems::ExtractorSystem::Update(context->worldMap);
        Systems::ProductionSystem::Update(context->worldMap);

        if (IsKeyPressed(KEY_ESCAPE)) {
            context->currentState =
                Data::CoreData::AppState::PAUSED;
        }
    }

    void ActiveSimulationState::Draw(Data::CoreData::GameContext* context) {
        ClearBackground(Color{20, 20, 20, 255});

        Systems::CameraSystem::BeginWorldDrawing();

        Interface::World::MapRenderer::Draw(context->worldMap);
        Interface::World::ConveyorRenderer::Draw(context->worldMap);
        Interface::World::MapRenderer::DrawPowerCables(context->worldMap, context->buildingMenu.wiring);
        Interface::World::ConveyorRenderer::DrawPlacementPreview(
            context->buildingMenu.conveyorPreview.plan
        );
        Interface::World::PlayerRenderer::Draw(context->player);
        Interface::World::MapRenderer::DrawBuildingPlacementPreview(context->buildingMenu);

        Systems::CameraSystem::EndWorldDrawing();

        Interface::UI::BuildingMenuRenderer::Draw(context);
        const auto cursor = GetMousePosition();
        const auto& menu = context->buildingMenu;
        if (!CheckCollisionPointRec(cursor, menu.toggleButtonBounds) &&
            (!menu.isOpen || !CheckCollisionPointRec(cursor, menu.panelBounds))) {
            const auto worldCursor = Systems::CameraSystem::GetWorldMousePosition();
            const auto tile = Systems::MapSystem::PixelToTile(
                static_cast<int>(std::floor(worldCursor.x)), static_cast<int>(std::floor(worldCursor.y)));
            const auto* building = Systems::BuildingSystem::GetBuildingAt(context->worldMap, tile);
            const bool isBuildMode = menu.selectedBuilding != Data::WorldData::BuildingType::NONE ||
                menu.wiring.isSelected;
            if (building && building->type == Data::WorldData::BuildingType::BURNER_FURNACE) {
                Interface::World::MapRenderer::DrawBurnerTooltip(
                    context->worldMap, *building, context->player, cursor, isBuildMode);
            } else if (building && building->type == Data::WorldData::BuildingType::COAL_GENERATOR) {
                Interface::World::MapRenderer::DrawGeneratorTooltip(
                    context->worldMap, *building, cursor,
                    Systems::InteractionSystem::CanReachByHand(context->player, tile), isBuildMode);
            } else {
                Interface::World::MapRenderer::DrawStorageTooltip(
                    Systems::StorageSystem::GetSummary(context->worldMap, tile), cursor);
            }
        }
    }

    // Pause menu state

    void PausedState::Update(Data::CoreData::GameContext* context) {
        if (IsKeyPressed(KEY_ESCAPE)) {
            context->currentState = Data::CoreData::AppState::ACTIVE_SIMULATION;
        }

        if (IsKeyPressed(KEY_Q)) {
            context->currentState = Data::CoreData::AppState::MAIN_MENU;
        }
    }

    void PausedState::Draw(Data::CoreData::GameContext* context) {
        ClearBackground(DARKGRAY);

        // TODO: Replace with dedicated pause menu UI.
        DrawText("OYUN DURAKLATILDI", 10, 10, 20, RED);
        DrawText("Devam: ESC | Ana Menu: Q", 10, 40, 20, LIGHTGRAY);
    }

} // namespace Engine::Core
