#include "../../include/Systems/BuildingMenuSystem.h"

#include "raylib.h"

#include <utility>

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
        const auto addItem = [&](BuildingMenuItem item) {
            item.bounds = {
                state->panelBounds.x + PANEL_PADDING,
                state->panelBounds.y + ITEM_OFFSET_Y +
                    static_cast<float>(state->currentCategoryItems.size()) * (ITEM_HEIGHT + 8.0f),
                ITEM_WIDTH,
                ITEM_HEIGHT
            };
            state->currentCategoryItems.push_back(std::move(item));
        };

        switch (state->activeCategory) {
            case BuildingCategory::EXTRACTION:
                addItem({.type = BuildingType::MINER, .name = "Kazici",
                         .description = "Damar uzerinden cevher cikarir."});
                break;
            case BuildingCategory::LOGISTICS:
                addItem({.type = BuildingType::CONVEYOR_BELT, .name = "Konveyor",
                         .description = "Esyalari tasir.", .cost = {{ItemType::IRON_ORE, 2}}});
                addItem({.type = BuildingType::MERGER, .name = "Birlestirici",
                         .description = "Iki banttan sirayla esya alir."});
                addItem({.type = BuildingType::SPLITTER, .name = "Ayirici",
                         .description = "Esyalari acik cikislara dagitir."});
                addItem({.type = BuildingType::STORAGE, .name = "Depo",
                         .description = "Banttan gelen kulceleri biriktirir."});
                break;
            case BuildingCategory::PRODUCTION:
                addItem({.type = BuildingType::BURNER_FURNACE, .name = "Basit Firin",
                         .description = "Komurle calisir ve elle doldurulur."});
                addItem({.type = BuildingType::FURNACE, .name = "Firin",
                         .description = "Demir cevherini kulceye donusturur."});
                break;
            case BuildingCategory::POWER:
                addItem({.type = BuildingType::COAL_GENERATOR, .name = "Komur Jeneratoru",
                         .description = "Komur yakarak elektrik sebekesine guc verir."});
                addItem({.type = BuildingType::POWER_POLE, .name = "Elektrik Diregi",
                         .description = "Kablolari birbirine baglar."});
                addItem({.name = "Kablo", .description = "Iki baglanti noktasi arasina kablo ceker.",
                         .isCableTool = true});
                break;
            default:
                break;
        }
    }

    bool Update(Data::UIData::BuildingMenuState* state) {

        const Vector2 mousePosition = GetMousePosition();
        if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            state->isMenuClickConsumed = false;
        }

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

            if (!state->isMenuClickConsumed) {
                state->isMenuClickConsumed = true;
                state->isOpen = !state->isOpen;
                if (state->isOpen) {
                    LoadCategoryItems(state);
                }
            }

            return true;
        }

        if (!IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
            state->isCancelingPlacement = false;
        }
        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) &&
            (state->selectedBuilding != Data::WorldData::BuildingType::NONE || state->wiring.isSelected)) {
            state->selectedBuilding = Data::WorldData::BuildingType::NONE;
            state->wiring = {};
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

        if (!IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || state->isMenuClickConsumed) {
            return true;
        }
        state->isMenuClickConsumed = true;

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
            state->wiring = {.isSelected = item.isCableTool, .clickConsumed = item.isCableTool};
            break;
        }

        return true;
    }

} // namespace Systems::BuildingMenuSystem
