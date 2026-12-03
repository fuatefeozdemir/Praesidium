#include "../../include/Systems/BuildingMenuSystem.h"

#include "raylib.h"

namespace {

    constexpr float PANEL_PADDING = 20.0f;

    constexpr float ITEM_WIDTH = 200.0f;
    constexpr float ITEM_HEIGHT = 40.0f;
    constexpr float ITEM_OFFSET_Y = 60.0f;

    constexpr float TOGGLE_BUTTON_MARGIN = 20.0f;

}

namespace Systems::BuildingMenuSystem {

    void LoadCategoryItems(Data::UIData::BuildingMenuState* state) {
        using namespace Data::UIData;
        using namespace Data::WorldData;

        state->currentCategoryItems.clear();
        BuildingMenuItem item{};

        switch (state->activeCategory) {
            case BuildingCategory::EXTRACTION:
                item.type = BuildingType::MINER;
                item.name = "Kazici";
                item.description = "Damar uzerinden cevher cikarir.";
                break;
            case BuildingCategory::LOGISTICS:
                item.type = BuildingType::CONVEYOR_BELT;
                item.name = "Konveyor";
                item.description = "Esyalari tasir.";
                item.cost[ItemType::IRON_ORE] = 2;
                break;
            case BuildingCategory::PRODUCTION:
                item.type = BuildingType::FURNACE;
                item.name = "Firin";
                item.description = "Demir cevherini kulceye donusturur.";
                break;
            default:
                return;
        }

        item.bounds = {
            state->panelBounds.x + PANEL_PADDING,
            state->panelBounds.y + ITEM_OFFSET_Y,
            ITEM_WIDTH,
            ITEM_HEIGHT
        };
        state->currentCategoryItems.push_back(item);
    }

    bool Update(Data::UIData::BuildingMenuState* state) {

        const Vector2 mousePosition = GetMousePosition();

        state->toggleButtonBounds.x =
            static_cast<float>(GetScreenWidth()) -
            state->toggleButtonBounds.width -
            TOGGLE_BUTTON_MARGIN;

        state->toggleButtonBounds.y =
            static_cast<float>(GetScreenHeight()) -
            state->toggleButtonBounds.height -
            TOGGLE_BUTTON_MARGIN;

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
            CheckCollisionPointRec(mousePosition, state->toggleButtonBounds)) {

            state->isOpen = !state->isOpen;

            if (state->isOpen) {
                LoadCategoryItems(state);
            }

            return true;
        }

        if (!IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
            state->isCancelingPlacement = false;
        }
        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) &&
            state->selectedBuilding != Data::WorldData::BuildingType::NONE) {
            state->selectedBuilding = Data::WorldData::BuildingType::NONE;
            state->isCancelingPlacement = true;
        }
        if (state->isCancelingPlacement) {
            return true;
        }

        if (!state->isOpen) {
            return false;
        }

        if (!CheckCollisionPointRec(mousePosition, state->panelBounds)) {
            return false;
        }

        if (!IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            return true;
        }

        for (const auto& tab : Data::UIData::BuildingMenuTabs) {
            if (CheckCollisionPointRec(mousePosition, tab.GetBounds(state->panelBounds))) {
                state->activeCategory = tab.category;
                LoadCategoryItems(state);
                return true;
            }
        }

        for (const auto& item : state->currentCategoryItems) {

            if (!CheckCollisionPointRec(mousePosition, item.bounds)) {
                continue;
            }

            state->selectedBuilding = item.type;
            break;
        }

        return true;
    }

} // namespace Systems::BuildingMenuSystem
