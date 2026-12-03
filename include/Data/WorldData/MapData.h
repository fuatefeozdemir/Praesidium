#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "../CoreData/Vector2Int.h"
#include "BuildingData.h"
#include "ItemData.h"

namespace Data::WorldData {

    // Memory Limits

    constexpr int CHUNK_SIZE = 128;

    constexpr int MAX_BUILDINGS = 65536;
    constexpr int MAX_INVENTORIES = 30000;
    constexpr int MAX_PRODUCTIONS = 15000;
    constexpr int MAX_EXTRACTORS = 10000;
    constexpr int MAX_POWER_COMPONENTS = 40000;
    constexpr int MAX_CONVEYORS = 50000;
    constexpr int MAX_JUNCTIONS = 10000;

    enum class FloorType : uint8_t {
        STONE,
        DIRT,
        SAND,
        WATER
    };

    enum class ChunkState {
        UNLOADED,
        LOADED,
        VISIBLE
    };

    // Spatial Data

    struct Tile {
        FloorType floor = FloorType::STONE;
        ItemType ore = ItemType::NONE;
        BuildingId buildingId = -1;
        bool isPassable = true;
    };

    struct Chunk {
        CoreData::Vector2Int position;
        ChunkState state = ChunkState::UNLOADED;

        Tile tiles[CHUNK_SIZE * CHUNK_SIZE];

        // Spatial Index
        std::vector<BuildingId> buildingIds;
    };

    struct Vector2IntHash {
        std::size_t operator()(const CoreData::Vector2Int& v) const noexcept {
            return (static_cast<uint64_t>(static_cast<uint32_t>(v.x)) << 32) |
                   static_cast<uint32_t>(v.y);
        }
    };

    struct PowerCable {
        BuildingId first;
        BuildingId second;

        bool Contains(BuildingId id) const {
            return first == id || second == id;
        }
    };

    struct PowerGrid {
        std::vector<PowerCable> cables;
        std::unordered_map<BuildingId, std::size_t> networkByNode;
        std::vector<int> availablePower;
        bool topologyDirty = true;

        void Disconnect(BuildingId id) {
            if (std::erase_if(cables, [id](const auto& cable) { return cable.Contains(id); }) != 0) {
                topologyDirty = true;
            }
        }
    };

    // World Map

    struct Map {
        // World Information

        uint64_t worldSeed = 0;
        int worldWidthChunks = 0;
        int worldHeightChunks = 0;

        // Loaded Chunks

        std::unordered_map<CoreData::Vector2Int, Chunk, Vector2IntHash> chunks;

        // ECS Storage

        int nextBuildingId = 1;

        Building buildings[MAX_BUILDINGS];
        int buildingCount = 0;

        HealthComponent healths[MAX_BUILDINGS];
        int healthCount = 0;

        InventoryComponent inventories[MAX_INVENTORIES];
        int inventoryCount = 0;

        ProductionComponent productions[MAX_PRODUCTIONS];
        int productionCount = 0;

        ExtractorComponent extractors[MAX_EXTRACTORS];
        int extractorCount = 0;

        PowerProducerComponent powerProducers[MAX_POWER_COMPONENTS];
        int powerProducerCount = 0;

        PowerConsumerComponent powerConsumers[MAX_POWER_COMPONENTS];
        int powerConsumerCount = 0;
        PowerGrid powerGrid;

        ConveyorComponent conveyors[MAX_CONVEYORS];
        int conveyorCount = 0;

        JunctionComponent junctions[MAX_JUNCTIONS];
        int junctionCount = 0;
    };

} // namespace Data::WorldData
