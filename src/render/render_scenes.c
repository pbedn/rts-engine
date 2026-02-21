/*
    Non-match scenes and shared top-bar scene switch button.
*/

#include <stdio.h>
#include "raylib.h"
#include "render_internal.h"
#include "../game/constants.h"
#include "../game/ui_blocks.h"
#include "../game/ui_layout.h"
#include "../game/ui_scale.h"

void Render_DrawSceneSwitchButton(const GameState *game)
{
    Rectangle button = UiLayout_GetSceneSwitchButton();
    Vector2 raw_mouse = GetMousePosition();
    bool hovered = UiScale_IsInViewport(raw_mouse) &&
                   CheckCollisionPointRec(UiScale_ScreenToVirtual(raw_mouse), button);
    UiBlocks_DrawButton(
        button,
        (game->active_scene == SCENE_MATCH) ? "Tech Tree" : "Match",
        "[T]",
        false,
        false,
        hovered
    );
}

void Render_DrawTechScene(const GameState *game)
{
    const int screen_width = UiScale_GetVirtualWidth();
    const int screen_height = UiScale_GetVirtualHeight();
    UiWindowLayout window = UiLayout_GetWindowLayout((float)screen_width - 120.0f, (float)screen_height - 420.0f, 64.0f, 56.0f);

    DrawRectangle(0, 0, screen_width, screen_height, (Color){21, 20, 27, 255});
    DrawRectangle(0, 0, screen_width, HUD_TOP_PANEL_HEIGHT, (Color){18, 24, 30, 230});
    DrawRectangle(0, screen_height - HUD_BOTTOM_PANEL_HEIGHT, screen_width, HUD_BOTTOM_PANEL_HEIGHT, (Color){16, 21, 27, 235});

    DrawText("Technology Progression", 20, 14, 26, (Color){220, 230, 245, 255});
    DrawText("Placeholder scene foundation (A4.2).", 20, 86, 24, (Color){200, 205, 220, 255});
    DrawText("Use [T] or top button to return to match.", 20, 122, 20, (Color){170, 195, 220, 255});

    UiBlocks_DrawPanel(window.frame, (Color){34, 38, 48, 240}, (Color){95, 120, 150, 220}, (Color){18, 22, 30, 230});
    DrawLine((int)window.frame.x + 1, (int)window.header.y + (int)window.header.height, (int)(window.frame.x + window.frame.width) - 2, (int)window.header.y + (int)window.header.height, (Color){95, 120, 150, 220});
    DrawText("TECH TREE", (int)window.header.x + 20, (int)window.header.y + 18, 24, (Color){210, 220, 235, 255});
    DrawText("Tech tree nodes will be rendered here in A5.", (int)window.body.x + 30, (int)window.body.y + 24, 24, (Color){190, 210, 230, 255});

    char stockpile_text[128];
    snprintf(
        stockpile_text,
        sizeof(stockpile_text),
        "F:%d W:%d S:%d G:%d  Pop:%d/%d",
        game->players[0].stockpile.food,
        game->players[0].stockpile.wood,
        game->players[0].stockpile.stone,
        game->players[0].stockpile.gold,
        game->players[0].population_used,
        game->players[0].population_cap
    );
    DrawText("Economy snapshot", 20, screen_height - HUD_BOTTOM_PANEL_HEIGHT + 16, 20, (Color){210, 220, 235, 255});
    DrawText(stockpile_text, 20, screen_height - HUD_BOTTOM_PANEL_HEIGHT + 44, 20, (Color){195, 210, 225, 255});

    Render_DrawSceneSwitchButton(game);
}

void Render_DrawMenuScene(const GameState *game)
{
    int screen_w = UiScale_GetVirtualWidth();
    int screen_h = UiScale_GetVirtualHeight();
    UiWindowLayout window = UiLayout_GetWindowLayout(760.0f, 360.0f, 94.0f, 70.0f);
    Rectangle panel = window.frame;

    DrawRectangleGradientV(0, 0, screen_w, screen_h, (Color){23, 27, 36, 255}, (Color){16, 20, 28, 255});
    DrawText("RTS Prototype", 28, 24, 46, (Color){228, 234, 244, 255});
    DrawText("Main Menu", 30, 76, 24, (Color){166, 190, 220, 255});
    UiBlocks_DrawPanel(panel, (Color){28, 34, 45, 238}, (Color){114, 144, 176, 240}, (Color){20, 25, 36, 240});

    DrawText("Resolution Presets", (int)panel.x + 32, (int)panel.y + 28, 30, (Color){214, 226, 240, 255});
    DrawText("Choose one preset (applies immediately):", (int)panel.x + 34, (int)panel.y + 68, 20, (Color){170, 192, 218, 255});

    Rectangle monitor_button = UiLayout_GetMenuMonitorButton();
    Rectangle laptop_button = UiLayout_GetMenuLaptopButton();
    Rectangle start_button = UiLayout_GetMenuStartButton();
    Color monitor_fill = (game->menu_selected_resolution == 0) ? (Color){62, 104, 148, 235} : (Color){48, 64, 86, 220};
    Color laptop_fill = (game->menu_selected_resolution == 1) ? (Color){62, 104, 148, 235} : (Color){48, 64, 86, 220};

    DrawRectangleRounded(monitor_button, 0.12f, 4, monitor_fill);
    DrawRectangleRoundedLinesEx(monitor_button, 0.12f, 4, 2.0f, (Color){130, 164, 198, 230});
    DrawRectangleRounded(laptop_button, 0.12f, 4, laptop_fill);
    DrawRectangleRoundedLinesEx(laptop_button, 0.12f, 4, 2.0f, (Color){130, 164, 198, 230});
    DrawText("Monitor: 1600 x 900 (16:9)", (int)monitor_button.x + 20, (int)monitor_button.y + 15, 26, (Color){230, 238, 248, 255});
    DrawText("Laptop: 1024 x 576 (16:9)", (int)laptop_button.x + 20, (int)laptop_button.y + 15, 26, (Color){230, 238, 248, 255});

    DrawRectangleRounded(start_button, 0.2f, 4, (Color){72, 132, 92, 240});
    DrawRectangleRoundedLinesEx(start_button, 0.2f, 4, 2.0f, (Color){156, 214, 174, 230});
    DrawText("Start Match", (int)start_button.x + 18, (int)start_button.y + 10, 20, (Color){236, 248, 240, 255});

    DrawText("F10 returns to this menu from in-game scenes.", (int)panel.x + 40, (int)panel.y + (int)panel.height - 42, 18, (Color){160, 184, 210, 255});
}

void Render_DrawOptionsScene(const GameState *game)
{
    (void)game;
    int screen_w = UiScale_GetVirtualWidth();
    int screen_h = UiScale_GetVirtualHeight();
    UiWindowLayout window = UiLayout_GetWindowLayout((float)screen_w * 0.78f, (float)screen_h * 0.72f, 70.0f, 56.0f);

    DrawRectangle(0, 0, screen_w, screen_h, (Color){18, 20, 24, 255});
    UiBlocks_DrawPanel(window.frame, (Color){34, 38, 48, 240}, (Color){95, 120, 150, 220}, (Color){18, 22, 30, 230});
    DrawText("OPTIONS", (int)window.header.x + 20, (int)window.header.y + 20, 28, (Color){214, 226, 240, 255});
    DrawText("Placeholder screen: input, graphics and audio panels go here.", (int)window.body.x + 20, (int)window.body.y + 26, 22, (Color){180, 200, 220, 255});
    DrawText("F10 - back to main menu", (int)window.footer.x + 20, (int)window.footer.y + 16, 20, (Color){160, 184, 210, 255});
}

void Render_DrawGameOverScene(const GameState *game)
{
    (void)game;
    int screen_w = UiScale_GetVirtualWidth();
    int screen_h = UiScale_GetVirtualHeight();
    UiWindowLayout window = UiLayout_GetWindowLayout((float)screen_w * 0.72f, (float)screen_h * 0.60f, 70.0f, 56.0f);

    DrawRectangle(0, 0, screen_w, screen_h, (Color){22, 12, 12, 255});
    UiBlocks_DrawPanel(window.frame, (Color){56, 28, 24, 240}, (Color){170, 114, 98, 220}, (Color){24, 11, 10, 230});
    DrawText("GAME OVER", (int)window.header.x + 20, (int)window.header.y + 20, 32, (Color){245, 212, 186, 255});
    DrawText("Placeholder screen for result summary and rematch actions.", (int)window.body.x + 20, (int)window.body.y + 26, 22, (Color){235, 190, 170, 255});
    DrawText("F10 - back to main menu", (int)window.footer.x + 20, (int)window.footer.y + 16, 20, (Color){230, 170, 150, 255});
}
