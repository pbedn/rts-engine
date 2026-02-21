#include "raylib.h"
#include "input.h"
#include "../game/game.h"
#include "../game/balance.h"
#include "../game/constants.h"
#include "../game/ui_scale.h"
#include "../core/gamestate.h"
#include "../core/coords.h"

static bool Input_PointInRect(float x, float y, float rx, float ry, float rw, float rh);
static void Input_SetWindowSizeCentered(int width, int height);
static Vector2 Input_GetVirtualMouse(void);

/*
    Input module interprets user intent.

    It does NOT:
    - Move units directly
    - Render anything

    It issues commands (set target).
*/

void Input_Process(GameState *game)
{
    if (IsKeyPressed(KEY_F10) && game->active_scene != SCENE_MENU)
    {
        Game_OpenMenu(game);
        return;
    }

    if (game->active_scene == SCENE_MENU)
    {
        int screen_w = UiScale_GetVirtualWidth();
        int screen_h = UiScale_GetVirtualHeight();
        float panel_w = 760.0f;
        float panel_h = 360.0f;
        float panel_x = (screen_w - panel_w) * 0.5f;
        float panel_y = (screen_h - panel_h) * 0.5f;

        Rectangle monitor_button = {panel_x + 40.0f, panel_y + 110.0f, panel_w - 80.0f, 56.0f};
        Rectangle laptop_button = {panel_x + 40.0f, panel_y + 190.0f, panel_w - 80.0f, 56.0f};
        Rectangle start_button = {panel_x + panel_w - 210.0f, panel_y + panel_h - 70.0f, 170.0f, 42.0f};

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 raw_mouse = GetMousePosition();
            if (!UiScale_IsInViewport(raw_mouse))
            {
                return;
            }
            Vector2 mouse = Input_GetVirtualMouse();
            if (Input_PointInRect(mouse.x, mouse.y, monitor_button.x, monitor_button.y, monitor_button.width, monitor_button.height))
            {
                Input_SetWindowSizeCentered(MENU_RES_MONITOR_W, MENU_RES_MONITOR_H);
                game->menu_selected_resolution = 0;
                return;
            }
            if (Input_PointInRect(mouse.x, mouse.y, laptop_button.x, laptop_button.y, laptop_button.width, laptop_button.height))
            {
                Input_SetWindowSizeCentered(MENU_RES_LAPTOP_W, MENU_RES_LAPTOP_H);
                game->menu_selected_resolution = 1;
                return;
            }
            if (Input_PointInRect(mouse.x, mouse.y, start_button.x, start_button.y, start_button.width, start_button.height))
            {
                Game_StartMatch(game);
                return;
            }
        }

        if (IsKeyPressed(KEY_ENTER))
        {
            Game_StartMatch(game);
        }
        return;
    }

    if (IsKeyPressed(KEY_T))
    {
        Game_ToggleScene(game);
        return;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        Vector2 raw_mouse = GetMousePosition();
        if (!UiScale_IsInViewport(raw_mouse))
        {
            return;
        }
        Vector2 mouse = Input_GetVirtualMouse();
        bool in_scene_button =
            mouse.x >= HUD_SCENE_BUTTON_X &&
            mouse.x <= HUD_SCENE_BUTTON_X + HUD_SCENE_BUTTON_W &&
            mouse.y >= HUD_SCENE_BUTTON_Y &&
            mouse.y <= HUD_SCENE_BUTTON_Y + HUD_SCENE_BUTTON_H;
        if (in_scene_button)
        {
            Game_ToggleScene(game);
            return;
        }
    }

    if (game->active_scene != SCENE_MATCH)
    {
        return;
    }

    Balance_ProcessDebugHotkeys(game);

    if (!game->build_mode_enabled && IsKeyPressed(KEY_Q) && game->selected_building_id >= 0)
    {
        game->input.has_train_request = true;
        game->input.train_building_id = game->selected_building_id;
    }

    if (game->build_mode_enabled && IsKeyPressed(KEY_ONE))
    {
        game->selected_build_type = BUILDING_TYPE_HOUSE;
    }
    if (game->build_mode_enabled && IsKeyPressed(KEY_TWO))
    {
        game->selected_build_type = BUILDING_TYPE_STORAGE_PIT;
    }

    if (IsKeyPressed(KEY_B))
    {
        game->build_mode_enabled = !game->build_mode_enabled;
    }

    if (game->build_mode_enabled && IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
    {
        Vector2 raw_mouse = GetMousePosition();
        if (!UiScale_IsInViewport(raw_mouse))
        {
            return;
        }
        Vector2 mouse = Input_GetVirtualMouse();
        bool mouse_over_hud = mouse.y < HUD_TOP_PANEL_HEIGHT ||
                              mouse.y >= (UiScale_GetVirtualHeight() - HUD_BOTTOM_PANEL_HEIGHT);
        if (!mouse_over_hud)
        {
            Vector2 tile = Map_WorldToTile(mouse.x, mouse.y);
            int tx = (int)tile.x;
            int ty = (int)tile.y;
            int building_id = GameState_FindBuildingAt(game, tx, ty, 0, true);
            if (building_id >= 0)
            {
                game->input.has_cancel_build_request = true;
                game->input.cancel_building_id = building_id;
                return;
            }
        }
    }

    if (game->build_mode_enabled && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        Vector2 raw_mouse = GetMousePosition();
        if (!UiScale_IsInViewport(raw_mouse))
        {
            return;
        }
        Vector2 mouse = Input_GetVirtualMouse();
        bool mouse_over_hud = mouse.y < HUD_TOP_PANEL_HEIGHT ||
                              mouse.y >= (UiScale_GetVirtualHeight() - HUD_BOTTOM_PANEL_HEIGHT);
        if (!mouse_over_hud)
        {
            Vector2 tile = Map_WorldToTile(mouse.x, mouse.y);
            game->input.has_build_request = true;
            game->input.build_tx = (int)tile.x;
            game->input.build_ty = (int)tile.y;
            game->input.build_type = game->selected_build_type;
            return;
        }
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        Vector2 raw_mouse = GetMousePosition();
        if (!UiScale_IsInViewport(raw_mouse))
        {
            return;
        }
        Vector2 mouse = Input_GetVirtualMouse();
        bool mouse_over_hud = mouse.y < HUD_TOP_PANEL_HEIGHT ||
                              mouse.y >= (UiScale_GetVirtualHeight() - HUD_BOTTOM_PANEL_HEIGHT);
        if (!mouse_over_hud)
        {
            game->selection_box.active = true;
            game->selection_box.start_x = (int)mouse.x;
            game->selection_box.start_y = (int)mouse.y;
            game->selection_box.end_x = (int)mouse.x;
            game->selection_box.end_y = (int)mouse.y;
        }
    }

    if (game->selection_box.active && IsMouseButtonDown(MOUSE_LEFT_BUTTON))
    {
        Vector2 mouse = Input_GetVirtualMouse();
        game->selection_box.end_x = (int)mouse.x;
        game->selection_box.end_y = (int)mouse.y;
    }

    if (game->selection_box.active && IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
    {
        Vector2 mouse = Input_GetVirtualMouse();

        game->selection_box.end_x = (int)mouse.x;
        game->selection_box.end_y = (int)mouse.y;
        game->selection_box.active = false;

        game->input.has_selection_request = true;
        game->input.selection_start_x = game->selection_box.start_x;
        game->input.selection_start_y = game->selection_box.start_y;
        game->input.selection_end_x = game->selection_box.end_x;
        game->input.selection_end_y = game->selection_box.end_y;
    }

    if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
    {
        Vector2 raw_mouse = GetMousePosition();
        if (!UiScale_IsInViewport(raw_mouse))
        {
            return;
        }
        Vector2 mouse = Input_GetVirtualMouse();
        bool mouse_over_hud = mouse.y < HUD_TOP_PANEL_HEIGHT ||
                              mouse.y >= (UiScale_GetVirtualHeight() - HUD_BOTTOM_PANEL_HEIGHT);
        if (mouse_over_hud)
        {
            return;
        }
        Vector2 tile = Map_WorldToTile(mouse.x, mouse.y);
        int tx = (int)tile.x;
        int ty = (int)tile.y;

        int assist_building_id = GameState_FindBuildingAt(game, tx, ty, 0, true);
        if (!game->build_mode_enabled && assist_building_id >= 0)
        {
            game->input.has_build_assist_request = true;
            game->input.assist_building_id = assist_building_id;
            return;
        }

        if (!game->build_mode_enabled && game->selected_building_id >= 0)
        {
            game->input.has_rally_order = true;
            game->input.rally_building_id = game->selected_building_id;
            game->input.rally_tx = tx;
            game->input.rally_ty = ty;
            return;
        }

        int unit_id = GameState_FindUnitAt(game, tx, ty);
        int resource_id = GameState_FindResourceAt(game, tx, ty);

        if (unit_id >= 0)
        {
            const Unit *target = &game->units[unit_id];
            if (target->owner_id != 0)
            {
                game->input.has_attack_order = true;
                game->input.attack_target_unit_id = unit_id;
                game->input.has_gather_order = false;
                game->input.has_move_order = false;
                return;
            }
        }

        if (resource_id >= 0)
        {
            game->input.has_gather_order = true;
            game->input.gather_resource_id = resource_id;
            game->input.has_attack_order = false;
            game->input.has_move_order = false;
            return;
        }

        game->input.has_move_order = true;
        game->input.has_attack_order = false;
        game->input.has_gather_order = false;
        game->input.move_tx = tx;
        game->input.move_ty = ty;
    }

    if (IsKeyPressed(KEY_F1))
    {
        game->debug_draw_pathfinding = !game->debug_draw_pathfinding;
    }
}

static bool Input_PointInRect(float x, float y, float rx, float ry, float rw, float rh)
{
    return x >= rx && x <= (rx + rw) &&
           y >= ry && y <= (ry + rh);
}

static void Input_SetWindowSizeCentered(int width, int height)
{
    SetWindowSize(width, height);

    int monitor = GetCurrentMonitor();
    int monitor_w = GetMonitorWidth(monitor);
    int monitor_h = GetMonitorHeight(monitor);

    int pos_x = (monitor_w - width) / 2;
    int pos_y = (monitor_h - height) / 2;
    if (pos_x < 0) pos_x = 0;
    if (pos_y < 0) pos_y = 0;
    SetWindowPosition(pos_x, pos_y);
}

static Vector2 Input_GetVirtualMouse(void)
{
    return UiScale_ScreenToVirtual(GetMousePosition());
}
