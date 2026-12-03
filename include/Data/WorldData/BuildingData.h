#pragma once

#include <array>
#include <cstdint>

#include "../CoreData/Vector2Int.h"
#include "RecipeData.h"

namespace Data::WorldData {

    using BuildingId = int;

    enum class BuildingType {
        NONE = 0,
        WALL,
        MINER,
        FURNACE,
        CONVEYOR_BELT,
        SPLITTER,
        COAL_GENERATOR,
        MERGER,
        STORAGE,
        BURNER_FURNACE,
        POWER_POLE
        // TODO: Expand with additional buildings.
    };

    enum class BuildingState {
        ACTIVE,
        DISABLED,
        NO_POWER,
        NO_INPUT,
        BROKEN
    };

    enum class Direction {
        NORTH,
        EAST,
        SOUTH,
        WEST
    };

    constexpr Direction GetOppositeDirection(Direction direction) {
        switch (direction) {
            case Direction::NORTH: return Direction::SOUTH;
            case Direction::EAST:  return Direction::WEST;
            case Direction::SOUTH: return Direction::NORTH;
            case Direction::WEST:  return Direction::EAST;
        }

        return Direction::NORTH;
    }

    constexpr CoreData::Vector2Int GetAdjacentPosition(
        CoreData::Vector2Int position,
        Direction direction) {

        switch (direction) {
            case Direction::NORTH: --position.y; break;
            case Direction::EAST:  ++position.x; break;
            case Direction::SOUTH: ++position.y; break;
            case Direction::WEST:  --position.x; break;
        }

        return position;
    }

    constexpr bool IsConveyorJunction(BuildingType type) {
        return type == BuildingType::MERGER || type == BuildingType::SPLITTER;
    }

    struct JunctionPorts {
        std::array<Direction, 2> inputs;
        std::array<Direction, 2> outputs;
        int inputCount;
        int outputCount;
    };

    constexpr JunctionPorts GetJunctionPorts(BuildingType type, Direction stem) {
        const auto left = static_cast<Direction>((static_cast<int>(stem) + 3) % 4);
        const auto right = static_cast<Direction>((static_cast<int>(stem) + 1) % 4);
        if (type == BuildingType::SPLITTER) {
            return {{stem}, {left, right}, 1, 2};
        }
        return {{left, right}, {stem}, 2, 1};
    }

    // Static Building Definitions

    struct BurnerProductionDefinition {
        ItemAmount inputCapacity{};
        ItemAmount fuelCapacity{};
        int fuelPerBatch = 0;
    };

    struct BuildingDefinition {
        BuildingType type;
        CoreData::Vector2Int defaultSize;
        int baseHealth;
        int maxTier;

        // Component Flags
        bool hasHealth;
        bool hasInventory;
        bool hasProduction;
        bool hasExtractor;
        bool hasPowerProducer;
        bool hasPowerConsumer;
        bool hasConveyor;
        bool hasJunction;
        ItemAmount conveyorInputCapacity{};
        int defaultRecipeId = -1;
        int storageCapacity = 0;
        int powerGenerationRate = 0;
        int powerConsumptionRate = 0;
        BurnerProductionDefinition burner{};

        constexpr bool HasConveyorInput() const {
            return conveyorInputCapacity.amount > 0 || storageCapacity > 0;
        }
    };

    // TODO: Load building definitions from external data.

    inline constexpr BuildingDefinition BuildingRegistry[] = {
        // Type,                       Size,   HP,   Tier, Health, Inv,   Prod,  Ext,   PwrProd, PwrCons, Conv,  Junction, Input capacity, Recipe
        { BuildingType::WALL,          {1, 1}, 500,  1,    true,   false, false, false, false,   false,   false, false },
        {
            .type = BuildingType::MINER,
            .defaultSize = {2, 2},
            .baseHealth = 200,
            .maxTier = 1,
            .hasHealth = true,
            .hasInventory = true,
            .hasExtractor = true,
            .hasPowerConsumer = true,
            .powerConsumptionRate = 1
        },
        {
            .type = BuildingType::FURNACE,
            .defaultSize = {2, 2},
            .baseHealth = 300,
            .maxTier = 1,
            .hasHealth = true,
            .hasInventory = true,
            .hasProduction = true,
            .hasPowerConsumer = true,
            .conveyorInputCapacity = {ItemType::IRON_ORE, 8},
            .defaultRecipeId = SMELT_IRON_RECIPE_ID,
            .powerConsumptionRate = 2
        },
        { BuildingType::CONVEYOR_BELT, {1, 1}, 50,   1,    true,   false, false, false, false,   false,   true,  false },
        { BuildingType::SPLITTER,      {1, 1}, 100,  1,    true,   false, false, false, false,   false,   false, true  },
        { BuildingType::MERGER,        {1, 1}, 100,  1,    true,   false, false, false, false,   false,   false, true  },
        {
            .type = BuildingType::COAL_GENERATOR,
            .defaultSize = {3, 3},
            .baseHealth = 400,
            .maxTier = 1,
            .hasHealth = true,
            .hasInventory = true,
            .hasPowerProducer = true,
            .conveyorInputCapacity = {ItemType::COAL, 8},
            .powerGenerationRate = 4
        },
        {
            .type = BuildingType::STORAGE,
            .defaultSize = {1, 1},
            .baseHealth = 150,
            .maxTier = 1,
            .hasHealth = true,
            .hasInventory = true,
            .storageCapacity = 128
        },
        {
            .type = BuildingType::BURNER_FURNACE,
            .defaultSize = {1, 1},
            .baseHealth = 150,
            .maxTier = 1,
            .hasHealth = true,
            .hasInventory = true,
            .hasProduction = true,
            .defaultRecipeId = SMELT_IRON_RECIPE_ID,
            .burner = {
                .inputCapacity = {ItemType::IRON_ORE, 8},
                .fuelCapacity = {ItemType::COAL, 8},
                .fuelPerBatch = 1
            }
        },
        {
            .type = BuildingType::POWER_POLE,
            .defaultSize = {1, 1},
            .baseHealth = 100,
            .maxTier = 1,
            .hasHealth = true
        }
    };

    inline const BuildingDefinition* GetBuildingDefinition(BuildingType type) {
        for (const auto& definition : BuildingRegistry) {
            if (definition.type == type) {
                return &definition;
            }
        }

        return nullptr;
    }

    // Building Instance

    struct Building {
        BuildingId id = 0;
        BuildingType type = BuildingType::NONE;
        int tier = 1;
        BuildingState state = BuildingState::ACTIVE;

        CoreData::Vector2Int position = {0, 0};
        CoreData::Vector2Int size = {1, 1};
        Direction direction = Direction::NORTH;

        // Component Indices (-1 = Not Assigned)
        int inventoryIndex = -1;
        int productionIndex = -1;
        int extractorIndex = -1;
        int powerProducerIndex = -1;
        int powerConsumerIndex = -1;
        int conveyorIndex = -1;
        int junctionIndex = -1;
        int healthIndex = -1;
    };

    // Components

    struct HealthComponent {
        BuildingId buildingId = -1;
        int currentHealth = 0;
    };

    struct InventoryComponent {
        BuildingId buildingId = -1;
        int items[static_cast<int>(ItemType::MAX_ITEM_COUNT)] = {0};
        int outputItems[static_cast<int>(ItemType::MAX_ITEM_COUNT)] = {0};
        int fuelCount = 0;

        int GetStoredItemCount() const {
            int count = 0;
            for (int amount : items) {
                count += amount;
            }
            return count;
        }
    };

    struct ProductionComponent {
        BuildingId buildingId = -1;
        int currentRecipeId = -1;
        int currentTick = 0;
        bool isProducing = false;
        int nextOutputPort = 0;
    };

    struct ExtractorComponent {
        BuildingId buildingId = -1;
        ItemType targetOre = ItemType::NONE;
        int ticksPerMine = 0;
        int currentTick = 0;
        int nextOutputPort = 0;
    };

    struct PowerProducerComponent {
        BuildingId buildingId = -1;
        int generationRate = 0;
        int fuelTicksRemaining = 0;
        bool isActive = false;
    };

    struct PowerConsumerComponent {
        BuildingId buildingId = -1;
        int consumptionRate = 0;
        int storedEnergy = 0;
        bool isPowered = false;
    };

    constexpr int MAX_CONVEYOR_ITEMS = 4;
    constexpr int CONVEYOR_PROGRESS_PER_TILE = 1024;
    constexpr int CONVEYOR_ITEM_SPACING =
    CONVEYOR_PROGRESS_PER_TILE / MAX_CONVEYOR_ITEMS;

    enum class ConveyorLayout {
        STRAIGHT,
        CORNER
    };

    struct ConveyorItem {
        Item item;
        uint16_t progress = 0; // 0-1024
    };

    struct ConveyorComponent {
        BuildingId buildingId = -1;

        ConveyorLayout layout = ConveyorLayout::STRAIGHT;
        Direction inputDirection = Direction::SOUTH;

        BuildingId previousBuildingId = -1;
        BuildingId nextBuildingId = -1;

        ConveyorItem items[MAX_CONVEYOR_ITEMS];
        int itemCount = 0;

        int speedPerTick = 16;
    };

    struct JunctionComponent {
        BuildingId buildingId = -1;
        int nextPort = 0;
    };

} // namespace Data::WorldData
