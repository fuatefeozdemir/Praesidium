#include "../../../include/Engine/Core/Application.h"

#include "../../../include/Engine/Core/GameStates.h"
#include "../../../include/Engine/Core/Window.h"

#include "../../../include/Interface/UI/MainMenuRenderer.h"

#include "../../../include/Systems/BuildingSystem.h"
#include "../../../include/Systems/CameraSystem.h"
#include "../../../include/Systems/MapSystem.h"
#include "../../../include/Systems/ChunkSystem.h"
#include "../../../include/Systems/PowerSystem.h"

#include "raylib.h"

namespace Engine::Core::Application {

    namespace {

        constexpr uint64_t WORLD_SEED = 12345;
        constexpr int WORLD_WIDTH = 100;
        constexpr int WORLD_HEIGHT = 100;

        constexpr double FIXED_TIME_STEP = 1.0 / 60.0;

        void FillDemoOrePatch(Data::WorldData::Map& map, Data::CoreData::Vector2Int deposit,
                              Data::WorldData::ItemType ore) {
            for (int y = 0; y < 3; ++y) {
                for (int x = 0; x < 3; ++x) {
                    auto* tile = Systems::MapSystem::GetOrCreateTile(
                        map, {deposit.x + x, deposit.y + y});
                    if (tile) {
                        tile->ore = ore;
                    }
                }
            }
        }

        void SetUpDemoPower(Data::WorldData::Map& map, Data::CoreData::Vector2Int position,
                            Data::WorldData::BuildingId generatorPole, Data::WorldData::BuildingId minerPole) {
            using namespace Data::WorldData;
            namespace Buildings = Systems::BuildingSystem;

            const auto generatorId = Buildings::CreateBuilding(
                map, BuildingType::COAL_GENERATOR, position, Direction::NORTH);
            const auto* generator = Buildings::GetBuilding(map, generatorId);
            if (!generator) {
                return;
            }

            // Start the coal line before its own miner can supply the generator.
            map.inventories[generator->inventoryIndex].items[static_cast<int>(ItemType::COAL)] = 1;
            const Data::CoreData::Vector2Int deposit{position.x - 2, position.y + 4};
            FillDemoOrePatch(map, deposit, ItemType::COAL);
            const auto miner = Buildings::CreateBuilding(map, BuildingType::MINER, deposit, Direction::NORTH);
            Buildings::CreateBuilding(map, BuildingType::CONVEYOR_BELT,
                                      {position.x - 1, position.y + 3}, Direction::NORTH);
            const auto turn = Buildings::CreateBuilding(map, BuildingType::CONVEYOR_BELT,
                                                        {position.x - 1, position.y + 2}, Direction::EAST);
            Buildings::SetConveyorDirections(map, turn, Direction::SOUTH, Direction::EAST);
            Systems::PowerSystem::ToggleCable(map, generatorId, generatorPole);
            Systems::PowerSystem::ToggleCable(map, minerPole, miner);
        }

        void SetUpMiningDemo(Data::CoreData::GameContext& context) {
            using namespace Data::WorldData;
            namespace Buildings = Systems::BuildingSystem;

            auto& map = context.worldMap;
            const auto spawn = Systems::MapSystem::PixelToTile(
                context.player.position.x, context.player.position.y);
            const Data::CoreData::Vector2Int deposit{spawn.x + 2, spawn.y};

            const auto northPole = Buildings::CreateBuilding(
                map, BuildingType::POWER_POLE, {spawn.x, spawn.y - 3}, Direction::NORTH);
            const auto southPole = Buildings::CreateBuilding(
                map, BuildingType::POWER_POLE, {spawn.x, spawn.y - 1}, Direction::NORTH);
            Systems::PowerSystem::ToggleCable(map, northPole, southPole);
            SetUpDemoPower(map, {spawn.x - 3, spawn.y - 5}, northPole, southPole);
            FillDemoOrePatch(map, deposit, ItemType::IRON_ORE);
            const auto ironMiner = Buildings::CreateBuilding(map, BuildingType::MINER, deposit, Direction::NORTH);
            for (int y = 1; y <= 3; ++y) {
                Systems::BuildingSystem::CreateBuilding(
                    map, BuildingType::CONVEYOR_BELT, {deposit.x, deposit.y - y}, Direction::NORTH);
            }
            const auto furnace = Buildings::CreateBuilding(
                map, BuildingType::FURNACE, {deposit.x, deposit.y - 5}, Direction::NORTH);
            Systems::PowerSystem::ToggleCable(map, southPole, ironMiner);
            Systems::PowerSystem::ToggleCable(map, northPole, furnace);
            for (int y = 6; y <= 8; ++y) {
                Systems::BuildingSystem::CreateBuilding(
                    map, BuildingType::CONVEYOR_BELT, {deposit.x, deposit.y - y}, Direction::NORTH);
            }
            Systems::BuildingSystem::CreateBuilding(
                map, BuildingType::STORAGE, {deposit.x, deposit.y - 9}, Direction::NORTH);
        }

        void InitializeEngine() {

            Window::Initialize();

            Systems::CameraSystem::Initialize();
            Systems::ChunkSystem::Initialize();
        }

        void InitializeGame(Data::CoreData::GameContext& context) {

            Interface::UI::MainMenuRenderer::Initialize();

            context.player = {
                "Oyuncu",
                {5000, 5000},
                300,
                16,
                Data::EntityData::PlayerActionState::IDLE,
                100,
                100,
                20,
                {}
            };

            Systems::MapSystem::Initialize(
                context.worldMap,
                WORLD_SEED,
                WORLD_WIDTH,
                WORLD_HEIGHT
            );
            SetUpMiningDemo(context);
        }

    } // namespace

    void Run() {

        InitializeEngine();

        auto* gameContext = new Data::CoreData::GameContext();
        InitializeGame(*gameContext);

        MainMenuState mainMenu;
        ActiveSimulationState activeSimulation;
        PausedState pausedSimulation;

        IGameState* activeState = &mainMenu;

        double accumulator = 0.0;

        while (!WindowShouldClose() &&
               gameContext->currentState != Data::CoreData::AppState::EXIT_REQUESTED) {

            if (IsKeyPressed(KEY_F11)) {
                ToggleFullscreen();
            }

            switch (gameContext->currentState) {

                case Data::CoreData::AppState::MAIN_MENU:
                    activeState = &mainMenu;
                    break;

                case Data::CoreData::AppState::ACTIVE_SIMULATION:
                    activeState = &activeSimulation;
                    break;

                case Data::CoreData::AppState::PAUSED:
                    activeState = &pausedSimulation;
                    break;

                default:
                    break;
            }

            accumulator += GetFrameTime();

            while (accumulator >= FIXED_TIME_STEP) {
                activeState->Update(gameContext);
                accumulator -= FIXED_TIME_STEP;
            }

            BeginDrawing();
            activeState->Draw(gameContext);
            EndDrawing();
        }

        Interface::UI::MainMenuRenderer::Close();

        delete gameContext;

        Window::Close();
    }

} // namespace Engine::Core::Application
