#include "../../../include/Interface/UI/BuildingMenuRenderer.h"

#include "raylib.h"

namespace {

    constexpr float PANEL_BORDER_THICKNESS = 2.0f;
    constexpr float BUTTON_BORDER_THICKNESS = 1.0f;

    constexpr int TITLE_FONT_SIZE = 20;
    constexpr int SMALL_FONT_SIZE = 10;

} // namespace

namespace Interface::UI::BuildingMenuRenderer {

    void Draw(const Data::CoreData::GameContext* context) {

        const auto& menu = context->buildingMenu;

        // Toggle Button

        const Color toggleColor =
            menu.isOpen ? RED : DARKGRAY;

        DrawRectangleRec(menu.toggleButtonBounds, toggleColor);

        DrawRectangleLinesEx(
            menu.toggleButtonBounds,
            PANEL_BORDER_THICKNESS,
            LIGHTGRAY
        );

        DrawText(
            menu.isOpen ? "CLOSE" : "MENU",
            static_cast<int>(menu.toggleButtonBounds.x + 10),
            static_cast<int>(menu.toggleButtonBounds.y + 20),
            SMALL_FONT_SIZE,
            WHITE
        );

        // Build Mode Indicator

        if (menu.wiring.isSelected) {
            const char* label = menu.wiring.startId == -1
                ? "Kablo: ilk noktayi sec  |  Sag tik: iptal"
                : "Kablo: ikinci noktayi sec  |  Ayni kabloyu tekrar sec: sok";
            DrawText(label, (GetScreenWidth() - MeasureText(label, TITLE_FONT_SIZE)) / 2,
                     20, TITLE_FONT_SIZE, GREEN);
        } else if (menu.selectedBuilding != Data::WorldData::BuildingType::NONE) {

            DrawText(
                "Build Mode Active (Right Click to Cancel)",
                GetScreenWidth() / 2 - 170,
                20,
                TITLE_FONT_SIZE,
                GREEN
            );
        }

        if (!menu.isOpen) {
            return;
        }

        // Main Panel

        DrawRectangleRec(
            menu.panelBounds,
            Fade(DARKGRAY, 0.95f)
        );

        DrawRectangleLinesEx(
            menu.panelBounds,
            PANEL_BORDER_THICKNESS,
            LIGHTGRAY
        );

        for (const auto& tab : Data::UIData::BuildingMenuTabs) {
            const auto bounds = tab.GetBounds(menu.panelBounds);
            const Color tabColor = menu.activeCategory == tab.category ? GRAY : DARKBLUE;
            DrawRectangleRec(bounds, tabColor);
            DrawText(
                tab.label,
                static_cast<int>(bounds.x + 10),
                static_cast<int>(bounds.y + 10),
                SMALL_FONT_SIZE,
                WHITE
            );
        }

        // Building Buttons

        for (const auto& item : menu.currentCategoryItems) {

            const bool selected = item.isCableTool ? menu.wiring.isSelected : menu.selectedBuilding == item.type;
            const Color buttonColor = selected ? GREEN : GRAY;

            DrawRectangleRec(item.bounds, buttonColor);

            DrawRectangleLinesEx(
                item.bounds,
                BUTTON_BORDER_THICKNESS,
                BLACK
            );

            DrawText(
                item.name.c_str(),
                static_cast<int>(item.bounds.x + 10),
                static_cast<int>(item.bounds.y + 10),
                TITLE_FONT_SIZE,
                WHITE
            );
        }
    }

} // namespace Interface::UI::BuildingMenuRenderer
