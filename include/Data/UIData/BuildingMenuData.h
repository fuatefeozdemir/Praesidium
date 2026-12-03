#pragma once

#include <map>
#include <string>
#include <vector>

#include "raylib.h"

#include "../EntityData/ActionData.h"
#include "../WorldData/BuildingData.h"
#include "../WorldData/ItemData.h"

namespace Data::UIData {

    enum class BuildingCategory {
        EXTRACTION,
        LOGISTICS,
        PRODUCTION,
        POWER,
        DEFENSE
    };

    struct BuildingMenuTab {
        BuildingCategory category;
        const char* label;
        float offsetX;

        constexpr Rectangle GetBounds(Rectangle panel) const {
            return {panel.x + offsetX, panel.y + 10.0f, 76.0f, 30.0f};
        }
    };

    inline constexpr BuildingMenuTab BuildingMenuTabs[] = {
        {BuildingCategory::EXTRACTION, "Mining", 20.0f},
        {BuildingCategory::LOGISTICS, "Logistics", 102.0f},
        {BuildingCategory::PRODUCTION, "Production", 184.0f},
        {BuildingCategory::POWER, "Power", 266.0f}
    };

    struct BuildingMenuItem {
        Data::WorldData::BuildingType type = Data::WorldData::BuildingType::NONE;

        std::string name;
        std::string description;
        bool isCableTool = false;

        // Building construction cost
        std::map<Data::WorldData::ItemType, int> cost;

        // UI bounds
        Rectangle bounds = {0.0f, 0.0f, 0.0f, 0.0f};

        // TODO: Consider replacing std::map with std::unordered_map
        // if item ordering is not required.
    };

    struct ConveyorPlacementPreview {
        bool isDragging = false;
        bool isAxisLocked = false;
        Data::CoreData::Vector2Int startTile{};
        Data::WorldData::Direction direction = Data::WorldData::Direction::NORTH;
        Data::EntityData::ConveyorPlacementPlan plan;
    };

    struct BuildingPlacementPreview {
        Data::CoreData::Vector2Int tile{};
        bool isVisible = false;
        bool canPlace = false;
        Data::WorldData::Direction direction = Data::WorldData::Direction::NORTH;
    };

    struct PowerWiringState {
        bool isSelected = false;
        bool clickConsumed = false;
        Data::WorldData::BuildingId startId = -1;
        Data::WorldData::BuildingId hoverId = -1;
        bool canToggle = false;
    };

    struct BuildingMenuState {
        bool isOpen = false;
        bool isCancelingPlacement = false;
        bool isMenuClickConsumed = false;

        BuildingCategory activeCategory = BuildingCategory::LOGISTICS;
        Data::WorldData::BuildingType selectedBuilding = Data::WorldData::BuildingType::NONE;
        ConveyorPlacementPreview conveyorPreview;
        BuildingPlacementPreview buildingPreview;
        PowerWiringState wiring;

        // Main panel bounds
        Rectangle panelBounds = {20.0f, 20.0f, 350.0f, 500.0f};

        // Toggle button bounds
        Rectangle toggleButtonBounds = {0.0f, 0.0f, 60.0f, 60.0f};

        // Visible buildings in the active category
        std::vector<BuildingMenuItem> currentCategoryItems;
    };

} // namespace Data::UIData
