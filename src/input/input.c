/*
    Input processing for menu, editor, and match scenes.
*/
#include "input.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "../game/game.h"
#include "../game/balance.h"
#include "../game/constants.h"
#include "../game/ui_layout.h"
#include "../game/ui_scale.h"
#include "../core/coords.h"
#include "../core/map_io.h"
#include "../core/preview_projection.h"

static bool Input_PointInRect(float x, float y, float rx, float ry, float rw, float rh);
static void Input_SetWindowSizeCentered(int width, int height);
static Vector2 Input_GetVirtualMouse(void);
static Vector2 Input_WorldToMapTile(const GameState *game, Vector2 world);
static void Input_HandleMenuScene(GameState *game);
static bool Input_HandleMatchMinimapNavigation(GameState *game, Vector2 mouse);
static void Input_HandleMatchCameraZoom(GameState *game);
static void Input_HandleMatchCameraPanning(GameState *game);
static Rectangle Input_MinimapWorldBounds(const GameState *game, bool iso_minimap);
static Rectangle Input_CameraPanBounds(void);
static bool Input_MenuStartSelectedMap(GameState *game);
static void Input_MenuRefreshMapList(GameState *game);
static int Input_MenuFindMapIndex(const GameState *game, const char *stem);
static bool Input_HandleMatchHudButtons(GameState *game, Vector2 mouse);
static bool Input_HasSelectedOwnedUnit(const GameState *game, int owner_id);
static bool Input_HasSelectedCarryingUnit(const GameState *game, int owner_id);
static void Input_ClearFocus(GameState *game);
static void Input_HandleEditorScene(GameState *game);
static void Input_EditorApplyAtTile(GameState *game, int tx, int ty, bool erase);
static void Input_EditorRemovePlayerStartAt(GameState *game, int tx, int ty);
static void Input_EditorRemoveResourceSpawnAt(GameState *game, int tx, int ty);
static void Input_EditorRemoveScriptObjectAt(GameState *game, int tx, int ty);
static void Input_EditorSetPlayerStart(GameState *game, int player_slot, int tx, int ty);
static void Input_EditorSetResourceSpawn(GameState *game, int tx, int ty, ResourceType type, int amount);
static void Input_EditorSetScriptObject(GameState *game, int tx, int ty, int type, int param);
static void Input_EditorBuildMapPath(const GameState *game, char *out_path, size_t out_size);
static void Input_EditorSetIoStatus(GameState *game, const char *text, bool is_error);
static void Input_EditorSetMapStem(GameState *game, const char *stem);
static const char *Input_EditorFileActionName(EditorFileAction action);

static const char *INPUT_MAP_STEM_ORTHO_PREVIEW = "default_v1";
static const char *INPUT_MAP_STEM_ISO_PREVIEW = "isometric_square";
static bool g_minimap_drag_active = false;

/*
    Input module interprets user intent.

    It does NOT:
    - Move units directly
    - Render anything

    It issues commands (set target).
*/

void Input_Process(GameState *game)
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        Input_ClearFocus(game);
        return;
    }

    if (IsKeyPressed(KEY_F10) && game->active_scene != SCENE_MENU)
    {
        Game_OpenMenu(game);
        return;
    }

    if ((game->active_scene == SCENE_MENU ||
         game->active_scene == SCENE_MATCH ||
         game->active_scene == SCENE_EDITOR) &&
        IsKeyPressed(KEY_F8))
    {
        game->render_preview_isometric = !game->render_preview_isometric;
        if (game->active_scene == SCENE_MENU)
        {
            const char *preferred = game->render_preview_isometric ? INPUT_MAP_STEM_ISO_PREVIEW : INPUT_MAP_STEM_ORTHO_PREVIEW;
            strncpy(game->menu_selected_map_stem, preferred, sizeof(game->menu_selected_map_stem) - 1);
            game->menu_selected_map_stem[sizeof(game->menu_selected_map_stem) - 1] = '\0';
            Input_MenuRefreshMapList(game);
        }
    }

    if (game->active_scene == SCENE_MENU)
    {
        Input_HandleMenuScene(game);
        return;
    }

    if (game->active_scene == SCENE_EDITOR)
    {
        Input_HandleEditorScene(game);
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
        Rectangle scene_button = UiLayout_GetSceneSwitchButton();
        bool in_scene_button = Input_PointInRect(
            mouse.x, mouse.y,
            scene_button.x, scene_button.y, scene_button.width, scene_button.height
        );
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

    Input_HandleMatchCameraZoom(game);

    {
        Vector2 raw_mouse = GetMousePosition();
        if (UiScale_IsInViewport(raw_mouse))
        {
            Vector2 mouse = Input_GetVirtualMouse();
            if (Input_HandleMatchMinimapNavigation(game, mouse))
            {
                return;
            }
        }
        else if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            g_minimap_drag_active = false;
        }
    }

    Input_HandleMatchCameraPanning(game);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        Vector2 raw_mouse = GetMousePosition();
        if (!UiScale_IsInViewport(raw_mouse))
        {
            return;
        }
        Vector2 mouse = Input_GetVirtualMouse();
        if (Input_HandleMatchHudButtons(game, mouse))
        {
            return;
        }
    }

    Balance_ProcessDebugHotkeys(game);

    bool has_selected_builder = Input_HasSelectedOwnedUnit(game, 0);
    if (!has_selected_builder)
    {
        game->build_mode_enabled = false;
    }

    if (!game->build_mode_enabled && IsKeyPressed(KEY_Q) && game->selected_building_id >= 0)
    {
        game->input.has_train_request = true;
        game->input.train_building_id = game->selected_building_id;
    }
    if (!game->build_mode_enabled && IsKeyPressed(KEY_R) && game->selected_building_id >= 0)
    {
        int building_id = game->selected_building_id;
        if (building_id >= 0 && building_id < game->building_count)
        {
            const Building *building = &game->buildings[building_id];
            if (building->active && building->owner_id == 0 && building->type == BUILDING_TYPE_TOWN_CENTER)
            {
                game->input.has_age_up_request = true;
                game->input.age_up_player_id = 0;
            }
        }
    }
    if (!game->build_mode_enabled && IsKeyPressed(KEY_Y) && game->selected_building_id >= 0)
    {
        int building_id = game->selected_building_id;
        if (building_id >= 0 && building_id < game->building_count)
        {
            const Building *building = &game->buildings[building_id];
            if (building->active && building->owner_id == 0 && building->type == BUILDING_TYPE_TOWN_CENTER)
            {
                game->input.has_research_request = true;
                game->input.research_player_id = 0;
                game->input.research_type = TECHNOLOGY_LOGISTICS;
            }
        }
    }
    if (!game->build_mode_enabled && IsKeyPressed(KEY_U) && game->selected_building_id >= 0)
    {
        int building_id = game->selected_building_id;
        if (building_id >= 0 && building_id < game->building_count)
        {
            const Building *building = &game->buildings[building_id];
            if (building->active && building->owner_id == 0 && building->type == BUILDING_TYPE_TOWN_CENTER)
            {
                game->input.has_research_request = true;
                game->input.research_player_id = 0;
                game->input.research_type = TECHNOLOGY_HAND_CART;
            }
        }
    }
    if (!game->build_mode_enabled && IsKeyPressed(KEY_I) && game->selected_building_id >= 0)
    {
        int building_id = game->selected_building_id;
        if (building_id >= 0 && building_id < game->building_count)
        {
            const Building *building = &game->buildings[building_id];
            if (building->active && building->owner_id == 0 && building->type == BUILDING_TYPE_TOWN_CENTER)
            {
                game->input.has_research_request = true;
                game->input.research_player_id = 0;
                game->input.research_type = TECHNOLOGY_PACK_FRAMES;
            }
        }
    }

    if (game->build_mode_enabled && IsKeyPressed(KEY_ONE))
    {
        game->selected_build_type = BUILDING_TYPE_HOUSE;
    }
    if (game->build_mode_enabled && IsKeyPressed(KEY_TWO))
    {
        game->selected_build_type = BUILDING_TYPE_STORAGE_PIT;
    }

    if (game->build_mode_enabled && IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
    {
        Vector2 raw_mouse = GetMousePosition();
        if (!UiScale_IsInViewport(raw_mouse))
        {
            return;
        }
        Vector2 mouse = Input_GetVirtualMouse();
        bool mouse_over_hud = UiLayout_IsPointOverHud(mouse);
        if (!mouse_over_hud)
        {
            Vector2 tile = Input_WorldToMapTile(game, mouse);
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
        bool mouse_over_hud = UiLayout_IsPointOverHud(mouse);
        if (!mouse_over_hud)
        {
            Vector2 tile = Input_WorldToMapTile(game, mouse);
            game->input.has_build_request = true;
            game->input.build_tx = (int)tile.x;
            game->input.build_ty = (int)tile.y;
            game->input.build_type = game->selected_build_type;
            game->input.build_queue_append = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            if (!game->input.build_queue_append)
            {
                game->build_mode_enabled = false;
            }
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
        bool mouse_over_hud = UiLayout_IsPointOverHud(mouse);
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
        bool mouse_over_hud = UiLayout_IsPointOverHud(mouse);
        if (mouse_over_hud)
        {
            return;
        }
        Vector2 tile = Input_WorldToMapTile(game, mouse);
        int tx = (int)tile.x;
        int ty = (int)tile.y;

        int assist_building_id = GameState_FindBuildingAt(game, tx, ty, 0, true);
        if (!game->build_mode_enabled && assist_building_id >= 0)
        {
            game->input.has_build_assist_request = true;
            game->input.assist_building_id = assist_building_id;
            return;
        }

        int dropoff_building_id = GameState_FindBuildingAt(game, tx, ty, 0, false);
        if (!game->build_mode_enabled && dropoff_building_id >= 0 && Input_HasSelectedCarryingUnit(game, 0))
        {
            game->input.has_dropoff_order = true;
            game->input.dropoff_building_id = dropoff_building_id;
            game->input.has_attack_order = false;
            game->input.has_gather_order = false;
            game->input.has_move_order = false;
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
        if (!game->debug_draw_pathfinding)
        {
            game->debug_show_tuning = false;
        }
    }
}

static bool Input_PointInRect(float x, float y, float rx, float ry, float rw, float rh)
{
    return x >= rx && x <= (rx + rw) &&
           y >= ry && y <= (ry + rh);
}

/*
    Minimap click/drag camera navigation.

    Clicking or dragging inside minimap moves camera so minimap cursor point
    becomes the center of the visible world view.
*/
static bool Input_HandleMatchMinimapNavigation(GameState *game, Vector2 mouse)
{
    if (!game || game->active_scene != SCENE_MATCH)
    {
        return false;
    }

    Rectangle minimap = UiLayout_GetMinimapRect();
    bool over_minimap = Input_PointInRect(mouse.x, mouse.y, minimap.x, minimap.y, minimap.width, minimap.height);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && over_minimap)
    {
        g_minimap_drag_active = true;
    }
    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
    {
        g_minimap_drag_active = false;
    }

    bool apply = (g_minimap_drag_active && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) ||
                 (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && over_minimap);
    if (!apply)
    {
        return false;
    }

    bool iso_minimap = game->render_preview_isometric;
    Rectangle world_bounds = Input_MinimapWorldBounds(game, iso_minimap);
    float world_min_x = world_bounds.x;
    float world_min_y = world_bounds.y;
    float world_max_x = world_bounds.x + world_bounds.width;
    float world_max_y = world_bounds.y + world_bounds.height;

    float min_u = 0.0f;
    float max_u = world_bounds.width;
    float min_v = 0.0f;
    float max_v = world_bounds.height;
    if (iso_minimap)
    {
        const float corners[4][2] = {
            {world_min_x, world_min_y},
            {world_max_x, world_min_y},
            {world_max_x, world_max_y},
            {world_min_x, world_max_y}
        };
        min_u = 1e9f;
        min_v = 1e9f;
        max_u = -1e9f;
        max_v = -1e9f;
        for (int i = 0; i < 4; ++i)
        {
            float u = corners[i][0] - corners[i][1];
            float v = (corners[i][0] + corners[i][1]) * 0.5f;
            if (u < min_u) min_u = u;
            if (u > max_u) max_u = u;
            if (v < min_v) min_v = v;
            if (v > max_v) max_v = v;
        }
    }

    float span_u = max_u - min_u;
    float span_v = max_v - min_v;
    if (span_u < 1.0f)
    {
        span_u = 1.0f;
    }
    if (span_v < 1.0f)
    {
        span_v = 1.0f;
    }

    float scale_x = minimap.width / span_u;
    float scale_y = minimap.height / span_v;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;
    float draw_w = span_u * scale;
    float draw_h = span_v * scale;
    float pad_x = minimap.x + (minimap.width - draw_w) * 0.5f;
    float pad_y = minimap.y + (minimap.height - draw_h) * 0.5f;

    float clamped_x = mouse.x;
    float clamped_y = mouse.y;
    if (clamped_x < pad_x) clamped_x = pad_x;
    if (clamped_x > pad_x + draw_w) clamped_x = pad_x + draw_w;
    if (clamped_y < pad_y) clamped_y = pad_y;
    if (clamped_y > pad_y + draw_h) clamped_y = pad_y + draw_h;

    if (iso_minimap)
    {
        float cx = pad_x + draw_w * 0.5f;
        float cy = pad_y + draw_h * 0.5f;
        float half_w = draw_w * 0.5f;
        float half_h = draw_h * 0.5f;
        if (half_w > 0.001f && half_h > 0.001f)
        {
            float nx = (clamped_x - cx) / half_w;
            float ny = (clamped_y - cy) / half_h;
            float manhattan = fabsf(nx) + fabsf(ny);
            if (manhattan > 1.0f)
            {
                float t = 1.0f / manhattan;
                nx *= t;
                ny *= t;
                clamped_x = cx + nx * half_w;
                clamped_y = cy + ny * half_h;
            }
        }
    }

    float world_x = world_min_x + ((clamped_x - pad_x) / draw_w) * world_bounds.width;
    float world_y = world_min_y + ((clamped_y - pad_y) / draw_h) * world_bounds.height;

    WorldCamera_SetWorldPosition(
        &game->world_camera,
        world_x - WORLD_ORIGIN_X - game->world_camera.viewport_w * 0.5f,
        world_y - WORLD_ORIGIN_Y - game->world_camera.viewport_h * 0.5f
    );
    WorldCamera_ClampToBounds(
        &game->world_camera,
        Input_CameraPanBounds()
    );
    return true;
}

static Rectangle Input_MinimapWorldBounds(const GameState *game, bool iso_minimap)
{
    (void)game;
    (void)iso_minimap;
    float pad_px = (float)(CAMERA_PAN_PADDING_TILES * TILE_SIZE);
    return (Rectangle){
        (float)WORLD_ORIGIN_X - pad_px,
        (float)WORLD_ORIGIN_Y - pad_px,
        (float)(MAP_WIDTH * TILE_SIZE) + pad_px * 2.0f,
        (float)(MAP_HEIGHT * TILE_SIZE) + pad_px * 2.0f
    };
}

static Rectangle Input_CameraPanBounds(void)
{
    float pad_px = (float)(CAMERA_PAN_PADDING_TILES * TILE_SIZE);
    return (Rectangle){
        -pad_px,
        -pad_px,
        (float)(MAP_WIDTH * TILE_SIZE) + pad_px * 2.0f,
        (float)(MAP_HEIGHT * TILE_SIZE) + pad_px * 2.0f
    };
}

/*
    Zoom match world camera while preserving world-space center.

    Controls:
    - mouse wheel over viewport
    - keyboard: plus and minus
*/
static void Input_HandleMatchCameraZoom(GameState *game)
{
    if (!game || game->active_scene != SCENE_MATCH)
    {
        return;
    }

    float zoom_delta = 0.0f;
    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD))
    {
        zoom_delta += 1.0f;
    }
    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT))
    {
        zoom_delta -= 1.0f;
    }

    Vector2 raw_mouse = GetMousePosition();
    if (UiScale_IsInViewport(raw_mouse))
    {
        zoom_delta += GetMouseWheelMove();
    }

    if (fabsf(zoom_delta) < 0.001f)
    {
        return;
    }

    float old_zoom = game->world_camera.zoom;
    if (old_zoom < CAMERA_ZOOM_MIN || old_zoom > CAMERA_ZOOM_MAX)
    {
        old_zoom = 1.0f;
    }

    float new_zoom = old_zoom + zoom_delta * CAMERA_ZOOM_STEP;
    if (new_zoom < CAMERA_ZOOM_MIN) new_zoom = CAMERA_ZOOM_MIN;
    if (new_zoom > CAMERA_ZOOM_MAX) new_zoom = CAMERA_ZOOM_MAX;
    if (fabsf(new_zoom - old_zoom) < 0.001f)
    {
        return;
    }

    Rectangle old_view = WorldCamera_GetViewRect(&game->world_camera);
    float center_x = old_view.x + old_view.width * 0.5f;
    float center_y = old_view.y + old_view.height * 0.5f;
    WorldCamera_SetZoom(&game->world_camera, new_zoom);

    int zoomed_w = (int)((float)UiScale_GetVirtualWidth() / new_zoom);
    int zoomed_h = (int)((float)(UiScale_GetVirtualHeight() - HUD_TOP_PANEL_HEIGHT - HUD_BOTTOM_PANEL_HEIGHT) / new_zoom);
    WorldCamera_SetViewport(&game->world_camera, zoomed_w, zoomed_h);
    WorldCamera_SetWorldPosition(
        &game->world_camera,
        center_x - game->world_camera.viewport_w * 0.5f,
        center_y - game->world_camera.viewport_h * 0.5f
    );
    WorldCamera_ClampToBounds(&game->world_camera, Input_CameraPanBounds());
}

/*
    Simple RTS camera panning.

    Controls:
    - keyboard: WASD + arrows
    - mouse: edge pan near world viewport borders
*/
static void Input_HandleMatchCameraPanning(GameState *game)
{
    if (!game || game->active_scene != SCENE_MATCH)
    {
        return;
    }

    float dx = 0.0f;
    float dy = 0.0f;

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
    {
        dx -= 1.0f;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
    {
        dx += 1.0f;
    }
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
    {
        dy -= 1.0f;
    }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
    {
        dy += 1.0f;
    }

    Vector2 raw_mouse = GetMousePosition();
    if (UiScale_IsInViewport(raw_mouse))
    {
        Vector2 mouse = Input_GetVirtualMouse();
        const float edge = 16.0f;
        const float world_top = (float)HUD_TOP_PANEL_HEIGHT;
        const float world_bottom = (float)(UiScale_GetVirtualHeight() - HUD_BOTTOM_PANEL_HEIGHT);
        if (mouse.y >= world_top && mouse.y <= world_bottom)
        {
            if (mouse.x <= edge)
            {
                dx -= 1.0f;
            }
            if (mouse.x >= (float)UiScale_GetVirtualWidth() - edge)
            {
                dx += 1.0f;
            }
            if (mouse.y <= world_top + edge)
            {
                dy -= 1.0f;
            }
            if (mouse.y >= world_bottom - edge)
            {
                dy += 1.0f;
            }
        }
    }

    if (dx == 0.0f && dy == 0.0f)
    {
        return;
    }

    if (dx != 0.0f && dy != 0.0f)
    {
        dx *= 0.70710678f;
        dy *= 0.70710678f;
    }

    const float speed = 14.0f;
    WorldCamera_SetWorldPosition(
        &game->world_camera,
        game->world_camera.world_x + dx * speed,
        game->world_camera.world_y + dy * speed
    );
    WorldCamera_ClampToBounds(
        &game->world_camera,
        Input_CameraPanBounds()
    );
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

static Vector2 Input_WorldToMapTile(const GameState *game, Vector2 world)
{
    if (game)
    {
        world = WorldCamera_VirtualToWorld(&game->world_camera, world);
    }

    MapProjectionMode projection = MAP_PROJECTION_ORTHOGRAPHIC;
    if (game && game->render_preview_isometric)
    {
        projection = MAP_PROJECTION_ISOMETRIC_DIAMOND;
        Vector2 off = PreviewProjection_GetIsoOffset(&game->map);
        world.x -= off.x;
        world.y -= off.y;
    }
    return Map_WorldToTileProjected(world.x, world.y, projection);
}

static int Input_MenuFindMapIndex(const GameState *game, const char *stem)
{
    if (!game || !stem)
    {
        return -1;
    }

    for (int i = 0; i < game->menu_map_count; ++i)
    {
        if (strcmp(game->menu_map_stems[i], stem) == 0)
        {
            return i;
        }
    }
    return -1;
}

static void Input_MenuRefreshMapList(GameState *game)
{
    if (!game)
    {
        return;
    }

    game->menu_map_count = MapIO_ListMapStems("maps", game->menu_map_stems, 64);
    if (game->menu_map_count <= 0)
    {
        game->menu_map_selected_index = 0;
        game->menu_map_scroll = 0;
        return;
    }

    int selected_index = Input_MenuFindMapIndex(game, game->menu_selected_map_stem);
    game->menu_map_selected_index = (selected_index >= 0) ? selected_index : 0;
    game->menu_map_scroll = game->menu_map_selected_index;
    if (game->menu_map_scroll > game->menu_map_count - 8)
    {
        game->menu_map_scroll = game->menu_map_count - 8;
    }
    if (game->menu_map_scroll < 0)
    {
        game->menu_map_scroll = 0;
    }
}

static bool Input_MenuStartSelectedMap(GameState *game)
{
    if (!game)
    {
        return false;
    }
    if (game->menu_map_count <= 0 ||
        game->menu_map_selected_index < 0 ||
        game->menu_map_selected_index >= game->menu_map_count)
    {
        strncpy(game->menu_status, "No maps found in maps/.", sizeof(game->menu_status) - 1);
        game->menu_status[sizeof(game->menu_status) - 1] = '\0';
        game->menu_status_error = true;
        return false;
    }

    const char *stem = game->menu_map_stems[game->menu_map_selected_index];
    const char *preferred = game->render_preview_isometric ? INPUT_MAP_STEM_ISO_PREVIEW : INPUT_MAP_STEM_ORTHO_PREVIEW;
    int preferred_index = Input_MenuFindMapIndex(game, preferred);
    if (preferred_index >= 0 && preferred_index < game->menu_map_count)
    {
        game->menu_map_selected_index = preferred_index;
        stem = game->menu_map_stems[preferred_index];
    }
    if (!Game_StartMatchWithMapStem(game, stem))
    {
        snprintf(game->menu_status, sizeof(game->menu_status), "Failed to load map '%s'.", stem);
        game->menu_status_error = true;
        return false;
    }

    snprintf(game->menu_status, sizeof(game->menu_status), "Loaded '%s'.", stem);
    game->menu_status_error = false;
    game->menu_map_picker_open = false;
    return true;
}

static void Input_HandleMenuScene(GameState *game)
{
    if (!game)
    {
        return;
    }

    Rectangle monitor_button = UiLayout_GetMenuMonitorButton();
    Rectangle laptop_button = UiLayout_GetMenuLaptopButton();
    Rectangle editor_button = UiLayout_GetMenuEditorButton();
    Rectangle start_button = UiLayout_GetMenuStartButton();
    Rectangle exit_button = UiLayout_GetMenuExitButton();

    if (game->menu_map_picker_open)
    {
        if (IsKeyPressed(KEY_ESCAPE))
        {
            game->menu_map_picker_open = false;
            return;
        }
        if (IsKeyPressed(KEY_UP))
        {
            if (game->menu_map_count > 0)
            {
                game->menu_map_selected_index--;
                if (game->menu_map_selected_index < 0)
                {
                    game->menu_map_selected_index = game->menu_map_count - 1;
                }
                if (game->menu_map_selected_index < game->menu_map_scroll)
                {
                    game->menu_map_scroll = game->menu_map_selected_index;
                }
                if (game->menu_map_selected_index >= game->menu_map_scroll + 8)
                {
                    game->menu_map_scroll = game->menu_map_selected_index - 7;
                }
                if (game->menu_map_scroll > game->menu_map_count - 8)
                {
                    game->menu_map_scroll = game->menu_map_count - 8;
                }
                if (game->menu_map_scroll < 0)
                {
                    game->menu_map_scroll = 0;
                }
            }
            return;
        }
        if (IsKeyPressed(KEY_DOWN))
        {
            if (game->menu_map_count > 0)
            {
                game->menu_map_selected_index++;
                if (game->menu_map_selected_index >= game->menu_map_count)
                {
                    game->menu_map_selected_index = 0;
                }
                if (game->menu_map_selected_index >= game->menu_map_scroll + 8)
                {
                    game->menu_map_scroll = game->menu_map_selected_index - 7;
                }
                if (game->menu_map_selected_index < game->menu_map_scroll)
                {
                    game->menu_map_scroll = game->menu_map_selected_index;
                }
                if (game->menu_map_scroll > game->menu_map_count - 8)
                {
                    game->menu_map_scroll = game->menu_map_count - 8;
                }
                if (game->menu_map_scroll < 0)
                {
                    game->menu_map_scroll = 0;
                }
            }
            return;
        }
        if (IsKeyPressed(KEY_ENTER))
        {
            (void)Input_MenuStartSelectedMap(game);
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
            Rectangle list_rect = UiLayout_GetMenuMapListRect();
            Rectangle start_map_button = UiLayout_GetMenuMapStartButton();
            Rectangle cancel_map_button = UiLayout_GetMenuMapCancelButton();

            if (Input_PointInRect(mouse.x, mouse.y, cancel_map_button.x, cancel_map_button.y, cancel_map_button.width, cancel_map_button.height))
            {
                game->menu_map_picker_open = false;
                return;
            }
            if (Input_PointInRect(mouse.x, mouse.y, start_map_button.x, start_map_button.y, start_map_button.width, start_map_button.height))
            {
                (void)Input_MenuStartSelectedMap(game);
                return;
            }
            if (Input_PointInRect(mouse.x, mouse.y, list_rect.x, list_rect.y, list_rect.width, list_rect.height))
            {
                const int visible_rows = 8;
                for (int row = 0; row < visible_rows; ++row)
                {
                    Rectangle row_rect = UiLayout_GetMenuMapRowRect(row);
                    if (!Input_PointInRect(mouse.x, mouse.y, row_rect.x, row_rect.y, row_rect.width, row_rect.height))
                    {
                        continue;
                    }

                    int map_index = game->menu_map_scroll + row;
                    if (map_index < game->menu_map_count)
                    {
                        game->menu_map_selected_index = map_index;
                    }
                    return;
                }
            }
        }
        return;
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP))
    {
        game->menu_focus_index = (game->menu_focus_index + 4) % 5;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN))
    {
        game->menu_focus_index = (game->menu_focus_index + 1) % 5;
    }

    if (IsKeyPressed(KEY_ONE))
    {
        Input_SetWindowSizeCentered(MENU_RES_MONITOR_W, MENU_RES_MONITOR_H);
        game->menu_selected_resolution = 0;
        game->menu_focus_index = 1;
        return;
    }
    if (IsKeyPressed(KEY_TWO))
    {
        Input_SetWindowSizeCentered(MENU_RES_LAPTOP_W, MENU_RES_LAPTOP_H);
        game->menu_selected_resolution = 1;
        game->menu_focus_index = 2;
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
        if (Input_PointInRect(mouse.x, mouse.y, monitor_button.x, monitor_button.y, monitor_button.width, monitor_button.height))
        {
            Input_SetWindowSizeCentered(MENU_RES_MONITOR_W, MENU_RES_MONITOR_H);
            game->menu_selected_resolution = 0;
            game->menu_focus_index = 1;
            return;
        }
        if (Input_PointInRect(mouse.x, mouse.y, laptop_button.x, laptop_button.y, laptop_button.width, laptop_button.height))
        {
            Input_SetWindowSizeCentered(MENU_RES_LAPTOP_W, MENU_RES_LAPTOP_H);
            game->menu_selected_resolution = 1;
            game->menu_focus_index = 2;
            return;
        }
        if (Input_PointInRect(mouse.x, mouse.y, start_button.x, start_button.y, start_button.width, start_button.height))
        {
            game->menu_focus_index = 0;
            Input_MenuRefreshMapList(game);
            game->menu_map_picker_open = true;
            return;
        }
        if (Input_PointInRect(mouse.x, mouse.y, editor_button.x, editor_button.y, editor_button.width, editor_button.height))
        {
            game->menu_focus_index = 3;
            Game_OpenEditor(game);
            return;
        }
        if (Input_PointInRect(mouse.x, mouse.y, exit_button.x, exit_button.y, exit_button.width, exit_button.height))
        {
            game->menu_focus_index = 4;
            CloseWindow();
            return;
        }
    }

    if (IsKeyPressed(KEY_E))
    {
        game->menu_focus_index = 3;
        Game_OpenEditor(game);
        return;
    }
    if (IsKeyPressed(KEY_X))
    {
        game->menu_focus_index = 4;
        CloseWindow();
        return;
    }

    if (IsKeyPressed(KEY_ENTER))
    {
        if (game->menu_focus_index == 1)
        {
            Input_SetWindowSizeCentered(MENU_RES_MONITOR_W, MENU_RES_MONITOR_H);
            game->menu_selected_resolution = 0;
            return;
        }
        if (game->menu_focus_index == 2)
        {
            Input_SetWindowSizeCentered(MENU_RES_LAPTOP_W, MENU_RES_LAPTOP_H);
            game->menu_selected_resolution = 1;
            return;
        }
        if (game->menu_focus_index == 3)
        {
            Game_OpenEditor(game);
            return;
        }
        if (game->menu_focus_index == 4)
        {
            CloseWindow();
            return;
        }

        Input_MenuRefreshMapList(game);
        game->menu_map_picker_open = true;
        return;
    }
}

static bool Input_HandleMatchHudButtons(GameState *game, Vector2 mouse)
{
    if (!UiLayout_IsPointOverHud(mouse))
    {
        return false;
    }

    bool has_selected_builder = Input_HasSelectedOwnedUnit(game, 0);

    for (int i = 0; i < 6; ++i)
    {
        Rectangle button = UiLayout_GetCommandButtonRect(i);
        if (!Input_PointInRect(mouse.x, mouse.y, button.x, button.y, button.width, button.height))
        {
            continue;
        }

        if (i == 0)
        {
            if (has_selected_builder)
            {
                game->build_mode_enabled = !game->build_mode_enabled;
            }
            if (game->build_mode_enabled && game->selected_build_type != BUILDING_TYPE_HOUSE && game->selected_build_type != BUILDING_TYPE_STORAGE_PIT)
            {
                game->selected_build_type = BUILDING_TYPE_HOUSE;
            }
            return true;
        }
        if (i == 1)
        {
            if (!game->build_mode_enabled && game->selected_building_id >= 0)
            {
                game->input.has_train_request = true;
                game->input.train_building_id = game->selected_building_id;
            }
            return true;
        }
        if (i == 2)
        {
            Game_ToggleScene(game);
            return true;
        }
        if (i == 3)
        {
            if (has_selected_builder)
            {
                game->selected_build_type = BUILDING_TYPE_HOUSE;
                game->build_mode_enabled = true;
            }
            return true;
        }
        if (i == 4)
        {
            if (has_selected_builder)
            {
                game->selected_build_type = BUILDING_TYPE_STORAGE_PIT;
                game->build_mode_enabled = true;
            }
            return true;
        }
        if (i == 5)
        {
            if (game->build_mode_enabled)
            {
                game->build_mode_enabled = false;
            }
            return true;
        }
    }

    return UiLayout_IsPointOverHud(mouse);
}

static bool Input_HasSelectedOwnedUnit(const GameState *game, int owner_id)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (unit->active && unit->owner_id == owner_id && unit->selected)
        {
            return true;
        }
    }
    return false;
}

static bool Input_HasSelectedCarryingUnit(const GameState *game, int owner_id)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (unit->active &&
            unit->owner_id == owner_id &&
            unit->selected &&
            unit->carry_amount > 0)
        {
            return true;
        }
    }
    return false;
}

static void Input_ClearFocus(GameState *game)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        game->units[i].selected = false;
    }

    game->selected_building_id = -1;
    game->build_mode_enabled = false;
    game->selection_box.active = false;
    game->input = (PendingInput){0};
}

static void Input_HandleEditorScene(GameState *game)
{
    if (game->editor.map_name_box.active)
    {
        int key = GetCharPressed();
        while (key > 0)
        {
            if (isalnum(key) || key == '_' || key == '-')
            {
                TextBox_AppendChar(&game->editor.map_name_box, (char)key);
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE))
        {
            TextBox_Backspace(&game->editor.map_name_box);
        }
        if (IsKeyPressed(KEY_ENTER))
        {
            if (game->editor.map_name_box.text[0] == '\0')
            {
                Input_EditorSetIoStatus(game, "Map name cannot be empty.", true);
            }
            else
            {
                char map_path[128];
                Input_EditorBuildMapPath(game, map_path, sizeof(map_path));
                bool ok = false;
                if (game->editor_file_action == EDITOR_FILE_ACTION_LOAD)
                {
                    ok = MapIO_LoadV1(&game->map, map_path);
                    if (ok)
                    {
                        Input_EditorSetMapStem(game, game->map.header.name);
                        game->editor.dirty = false;
                    }
                }
                else
                {
                    strncpy(game->map.header.name, game->editor.map_name_box.text, sizeof(game->map.header.name) - 1);
                    game->map.header.name[sizeof(game->map.header.name) - 1] = '\0';
                    ok = MapIO_SaveV1(&game->map, map_path);
                    if (ok)
                    {
                        game->editor.dirty = false;
                    }
                }

                if (ok)
                {
                    char status[128];
                    snprintf(status, sizeof(status), "Map %s.", Input_EditorFileActionName(game->editor_file_action));
                    Input_EditorSetIoStatus(game, status, false);
                }
                else
                {
                    char status[128];
                    snprintf(status, sizeof(status), "%s failed.", Input_EditorFileActionName(game->editor_file_action));
                    Input_EditorSetIoStatus(game, status, true);
                }
                TextBox_EndEdit(&game->editor.map_name_box);
                game->editor_file_action = EDITOR_FILE_ACTION_NONE;
            }
        }
        return;
    }

    if (IsKeyPressed(KEY_TAB))
    {
        game->editor.tool = (EditorTool)((game->editor.tool + 1) % EDITOR_TOOL_COUNT);
    }

    if (IsKeyPressed(KEY_P))
    {
        game->editor.player_slot = (game->editor.player_slot + 1) % MAX_PLAYERS;
    }
    if (IsKeyPressed(KEY_H))
    {
        game->map.header.rule_flags ^= MAP_RULE_NO_RUSH;
    }
    if (IsKeyPressed(KEY_V))
    {
        char reason[128];
        bool ok = MapIO_ValidateV1Detailed(&game->map, reason, (int)sizeof(reason));
        Input_EditorSetIoStatus(game, reason, !ok);
        return;
    }

    if (IsKeyPressed(KEY_ONE))
    {
        if (game->editor.tool == EDITOR_TOOL_RESOURCE_SPAWN)
            game->editor.resource_type = RESOURCE_TYPE_FOOD;
        else if (game->editor.tool == EDITOR_TOOL_SCRIPT_OBJECT)
            game->editor.script_object_type = MAP_SCRIPT_OBJECT_WAYPOINT;
        else
            game->editor.terrain_type = MAP_TERRAIN_GRASS;
    }
    if (IsKeyPressed(KEY_TWO))
    {
        if (game->editor.tool == EDITOR_TOOL_RESOURCE_SPAWN)
            game->editor.resource_type = RESOURCE_TYPE_WOOD;
        else if (game->editor.tool == EDITOR_TOOL_SCRIPT_OBJECT)
            game->editor.script_object_type = MAP_SCRIPT_OBJECT_TRIGGER_ZONE;
        else
            game->editor.terrain_type = MAP_TERRAIN_DIRT;
    }
    if (IsKeyPressed(KEY_THREE))
    {
        if (game->editor.tool == EDITOR_TOOL_RESOURCE_SPAWN)
            game->editor.resource_type = RESOURCE_TYPE_STONE;
        else if (game->editor.tool == EDITOR_TOOL_SCRIPT_OBJECT)
            game->editor.script_object_type = MAP_SCRIPT_OBJECT_AMBIENT_SPAWNER;
        else
            game->editor.terrain_type = MAP_TERRAIN_WATER;
    }
    if (IsKeyPressed(KEY_FOUR))
    {
        if (game->editor.tool == EDITOR_TOOL_RESOURCE_SPAWN)
            game->editor.resource_type = RESOURCE_TYPE_GOLD;
        else
            game->editor.terrain_type = MAP_TERRAIN_CLIFF;
    }

    if (IsKeyPressed(KEY_W))
    {
        game->editor.terrain_flags ^= MAP_TILEFLAG_WALKABLE;
    }
    if (IsKeyPressed(KEY_B))
    {
        game->editor.terrain_flags ^= MAP_TILEFLAG_BUILDABLE;
    }
    if (IsKeyPressed(KEY_R))
    {
        game->editor.terrain_flags ^= MAP_TILEFLAG_RESOURCE_ALLOWED;
    }

    if (IsKeyPressed(KEY_EQUAL))
    {
        if (game->editor.tool == EDITOR_TOOL_MOVE_COST)
            game->editor.move_cost++;
        else if (game->editor.tool == EDITOR_TOOL_RESOURCE_SPAWN)
            game->editor.resource_amount += 25;
        else if (game->editor.tool == EDITOR_TOOL_SCRIPT_OBJECT)
            game->editor.script_object_param += 1;
    }
    if (IsKeyPressed(KEY_MINUS))
    {
        if (game->editor.tool == EDITOR_TOOL_MOVE_COST)
            game->editor.move_cost--;
        else if (game->editor.tool == EDITOR_TOOL_RESOURCE_SPAWN)
            game->editor.resource_amount -= 25;
        else if (game->editor.tool == EDITOR_TOOL_SCRIPT_OBJECT)
            game->editor.script_object_param -= 1;
    }
    if (game->editor.move_cost < 1) game->editor.move_cost = 1;
    if (game->editor.move_cost > 255) game->editor.move_cost = 255;
    if (game->editor.resource_amount < 25) game->editor.resource_amount = 25;
    if (game->editor.resource_amount > 5000) game->editor.resource_amount = 5000;
    if (game->editor.script_object_param < 1) game->editor.script_object_param = 1;
    if (game->editor.script_object_param > 999) game->editor.script_object_param = 999;

    char map_path[128];
    Input_EditorBuildMapPath(game, map_path, sizeof(map_path));

    if (IsKeyPressed(KEY_F5))
    {
        game->editor_file_action = EDITOR_FILE_ACTION_SAVE;
        Input_EditorSetMapStem(game, "custom");
        TextBox_BeginEdit(&game->editor.map_name_box);
        Input_EditorSetIoStatus(game, "Type map name, then Enter to save.", false);
        return;
    }
    if (IsKeyPressed(KEY_F6))
    {
        game->editor_file_action = EDITOR_FILE_ACTION_LOAD;
        Input_EditorSetMapStem(game, "default_v1");
        TextBox_BeginEdit(&game->editor.map_name_box);
        Input_EditorSetIoStatus(game, "Type map name, then Enter to load.", false);
        return;
    }
    if (IsKeyPressed(KEY_ENTER))
    {
        MapIO_SaveV1(&game->map, map_path);
        Game_Init(game);
        Game_StartMatch(game);
        return;
    }

    Vector2 raw_mouse = GetMousePosition();
    if (!UiScale_IsInViewport(raw_mouse))
    {
        return;
    }
    Vector2 mouse = Input_GetVirtualMouse();
    bool mouse_over_hud = UiLayout_IsPointOverHud(mouse);
    if (mouse_over_hud)
    {
        return;
    }

    Vector2 tile = Input_WorldToMapTile(game, mouse);
    int tx = (int)tile.x;
    int ty = (int)tile.y;
    if (!Map_IsInside(&game->map, tx, ty))
    {
        return;
    }

    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))
    {
        Input_EditorApplyAtTile(game, tx, ty, false);
    }
    if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON))
    {
        Input_EditorApplyAtTile(game, tx, ty, true);
    }
}

static void Input_EditorApplyAtTile(GameState *game, int tx, int ty, bool erase)
{
    if (game->editor.tool == EDITOR_TOOL_TERRAIN)
    {
        Map_SetTerrainType(&game->map, tx, ty, erase ? MAP_TERRAIN_GRASS : (MapTerrainType)game->editor.terrain_type);
        game->editor.dirty = true;
        return;
    }

    if (game->editor.tool == EDITOR_TOOL_FLAGS)
    {
        Map_SetTerrainFlags(&game->map, tx, ty, erase ? (MAP_TILEFLAG_WALKABLE | MAP_TILEFLAG_BUILDABLE | MAP_TILEFLAG_RESOURCE_ALLOWED) : game->editor.terrain_flags);
        game->editor.dirty = true;
        return;
    }

    if (game->editor.tool == EDITOR_TOOL_MOVE_COST)
    {
        Map_SetMoveCost(&game->map, tx, ty, erase ? 1 : (unsigned char)game->editor.move_cost);
        game->editor.dirty = true;
        return;
    }

    if (game->editor.tool == EDITOR_TOOL_PLAYER_START)
    {
        if (erase)
            Input_EditorRemovePlayerStartAt(game, tx, ty);
        else
            Input_EditorSetPlayerStart(game, game->editor.player_slot, tx, ty);
        game->editor.dirty = true;
        return;
    }

    if (game->editor.tool == EDITOR_TOOL_RESOURCE_SPAWN)
    {
        if (erase)
            Input_EditorRemoveResourceSpawnAt(game, tx, ty);
        else
            Input_EditorSetResourceSpawn(game, tx, ty, game->editor.resource_type, game->editor.resource_amount);
        game->editor.dirty = true;
        return;
    }

    if (game->editor.tool == EDITOR_TOOL_SCRIPT_OBJECT)
    {
        if (erase)
            Input_EditorRemoveScriptObjectAt(game, tx, ty);
        else
            Input_EditorSetScriptObject(game, tx, ty, game->editor.script_object_type, game->editor.script_object_param);
        game->editor.dirty = true;
        return;
    }
}

static void Input_EditorRemovePlayerStartAt(GameState *game, int tx, int ty)
{
    for (int i = 0; i < game->map.player_start_count; ++i)
    {
        if (game->map.player_starts[i].tx != tx || game->map.player_starts[i].ty != ty)
        {
            continue;
        }
        for (int j = i + 1; j < game->map.player_start_count; ++j)
        {
            game->map.player_starts[j - 1] = game->map.player_starts[j];
        }
        game->map.player_start_count--;
        return;
    }
}

static void Input_EditorSetPlayerStart(GameState *game, int player_slot, int tx, int ty)
{
    for (int i = 0; i < game->map.player_start_count; ++i)
    {
        if (game->map.player_starts[i].player_slot == player_slot)
        {
            game->map.player_starts[i].tx = tx;
            game->map.player_starts[i].ty = ty;
            return;
        }
    }
    (void)Map_AddPlayerStart(&game->map, player_slot, tx, ty);
}

static void Input_EditorRemoveResourceSpawnAt(GameState *game, int tx, int ty)
{
    for (int i = 0; i < game->map.resource_spawn_count; ++i)
    {
        if (game->map.resource_spawns[i].tx != tx || game->map.resource_spawns[i].ty != ty)
        {
            continue;
        }
        for (int j = i + 1; j < game->map.resource_spawn_count; ++j)
        {
            game->map.resource_spawns[j - 1] = game->map.resource_spawns[j];
        }
        game->map.resource_spawn_count--;
        return;
    }
}

static void Input_EditorSetResourceSpawn(GameState *game, int tx, int ty, ResourceType type, int amount)
{
    for (int i = 0; i < game->map.resource_spawn_count; ++i)
    {
        if (game->map.resource_spawns[i].tx == tx && game->map.resource_spawns[i].ty == ty)
        {
            game->map.resource_spawns[i].type = type;
            game->map.resource_spawns[i].amount = amount;
            return;
        }
    }
    (void)Map_AddResourceSpawn(&game->map, tx, ty, type, amount);
}

static void Input_EditorRemoveScriptObjectAt(GameState *game, int tx, int ty)
{
    for (int i = 0; i < game->map.script_object_count; ++i)
    {
        if (game->map.script_objects[i].tx != tx || game->map.script_objects[i].ty != ty)
        {
            continue;
        }
        for (int j = i + 1; j < game->map.script_object_count; ++j)
        {
            game->map.script_objects[j - 1] = game->map.script_objects[j];
        }
        game->map.script_object_count--;
        return;
    }
}

static void Input_EditorSetScriptObject(GameState *game, int tx, int ty, int type, int param)
{
    for (int i = 0; i < game->map.script_object_count; ++i)
    {
        if (game->map.script_objects[i].tx == tx && game->map.script_objects[i].ty == ty)
        {
            game->map.script_objects[i].type = type;
            game->map.script_objects[i].param = param;
            return;
        }
    }
    (void)Map_AddScriptObject(&game->map, tx, ty, type, param);
}

static void Input_EditorBuildMapPath(const GameState *game, char *out_path, size_t out_size)
{
    if (!game || !out_path || out_size == 0)
    {
        return;
    }

    const char *stem = game->editor.map_name_box.text;

    snprintf(out_path, out_size, "maps/%s.map", stem);
}

static void Input_EditorSetIoStatus(GameState *game, const char *text, bool is_error)
{
    if (!game || !text)
    {
        return;
    }

    strncpy(game->editor.io_status, text, sizeof(game->editor.io_status) - 1);
    game->editor.io_status[sizeof(game->editor.io_status) - 1] = '\0';
    game->editor.io_status_error = is_error;
}

static void Input_EditorSetMapStem(GameState *game, const char *stem)
{
    if (!game || !stem)
    {
        return;
    }

    strncpy(game->editor.map_name_box.text, stem, sizeof(game->editor.map_name_box.text) - 1);
    game->editor.map_name_box.text[sizeof(game->editor.map_name_box.text) - 1] = '\0';
    strncpy(game->map.header.name, game->editor.map_name_box.text, sizeof(game->map.header.name) - 1);
    game->map.header.name[sizeof(game->map.header.name) - 1] = '\0';
}

static const char *Input_EditorFileActionName(EditorFileAction action)
{
    switch (action)
    {
        case EDITOR_FILE_ACTION_LOAD: return "loaded";
        case EDITOR_FILE_ACTION_SAVE: return "saved";
        case EDITOR_FILE_ACTION_NONE:
        default: return "saved";
    }
}
