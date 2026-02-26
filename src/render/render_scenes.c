/*
    Non-match scenes and shared top-bar scene switch button.
*/

#include <stdio.h>
#include "raylib.h"
#include "render_internal.h"
#include "../game/constants.h"
#include "../game/ui_blocks.h"
#include "../game/ui_containers.h"
#include "../game/ui_layout.h"
#include "../game/ui_scale.h"
#include "../core/coords.h"
#include "../core/preview_projection.h"

static const char *Render_EditorToolName(EditorTool tool)
{
    switch (tool)
    {
        case EDITOR_TOOL_TERRAIN: return "Terrain";
        case EDITOR_TOOL_FLAGS: return "Flags";
        case EDITOR_TOOL_MOVE_COST: return "Move Cost";
        case EDITOR_TOOL_PLAYER_START: return "Player Start";
        case EDITOR_TOOL_RESOURCE_SPAWN: return "Resource Spawn";
        case EDITOR_TOOL_SCRIPT_OBJECT: return "Script Object";
        case EDITOR_TOOL_COUNT:
        default: return "Unknown";
    }
}

static MapProjectionMode Render_EditorProjection(const GameState *game)
{
    if (game && game->render_preview_isometric)
    {
        return MAP_PROJECTION_ISOMETRIC_DIAMOND;
    }
    return MAP_PROJECTION_ORTHOGRAPHIC;
}

static MapProjectionMode g_editor_projection_mode = MAP_PROJECTION_ORTHOGRAPHIC;
static Vector2 g_editor_projection_offset = {0};

static Vector2 Render_EditorTileOrigin(const GameState *game, int tx, int ty)
{
    Vector2 pos = Map_TileToWorldProjected(tx, ty, Render_EditorProjection(game));
    pos.x += g_editor_projection_offset.x;
    pos.y += g_editor_projection_offset.y;
    return pos;
}

static Vector2 Render_EditorTileCenter(const GameState *game, int tx, int ty)
{
    Vector2 pos = Render_EditorTileOrigin(game, tx, ty);
    if (Render_EditorProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        pos.y += TILE_SIZE * 0.5f;
    }
    else
    {
        pos.x += TILE_SIZE * 0.5f;
        pos.y += TILE_SIZE * 0.5f;
    }
    return pos;
}

static bool Render_EditorPlayablePreviewTile(const GameState *game, int tx, int ty)
{
    if (!game)
    {
        return false;
    }
    if (!Map_IsInside(&game->map, tx, ty))
    {
        return false;
    }
    return Map_IsWalkableStatic(&game->map, tx, ty) &&
           Map_IsBuildableStatic(&game->map, tx, ty);
}

static void Render_EditorDrawTerrainCell(const GameState *game, int tx, int ty, Color fill, Color line)
{
    Vector2 tile_pos = Render_EditorTileOrigin(game, tx, ty);
    if (Render_EditorProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        float half_w = (float)TILE_SIZE;
        float half_h = TILE_SIZE * 0.5f;
        Vector2 top = tile_pos;
        Vector2 right = (Vector2){tile_pos.x + half_w, tile_pos.y + half_h};
        Vector2 bottom = (Vector2){tile_pos.x, tile_pos.y + half_h * 2.0f};
        Vector2 left = (Vector2){tile_pos.x - half_w, tile_pos.y + half_h};
        DrawTriangle(top, right, left, fill);
        DrawTriangle(bottom, right, left, fill);
        DrawLineV(top, right, line);
        DrawLineV(right, bottom, line);
        DrawLineV(bottom, left, line);
        DrawLineV(left, top, line);
        return;
    }

    DrawRectangle((int)tile_pos.x, (int)tile_pos.y, TILE_SIZE, TILE_SIZE, fill);
    DrawRectangleLines((int)tile_pos.x, (int)tile_pos.y, TILE_SIZE, TILE_SIZE, line);
}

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
    Rectangle content = UiContainer_Pad(panel, 24.0f);
    UiContainer rows = UiContainer_MakeVertical(content, 7, 8.0f);
    Rectangle heading_row = UiContainer_GetSlot(&rows, 0);
    Rectangle status_row = UiContainer_GetSlot(&rows, 6);

    DrawRectangleGradientV(0, 0, screen_w, screen_h, (Color){23, 27, 36, 255}, (Color){16, 20, 28, 255});
    DrawText("RTS Prototype", 28, 24, 46, (Color){228, 234, 244, 255});
    DrawText("Main Menu", 30, 76, 24, (Color){166, 190, 220, 255});
    UiBlocks_DrawPanel(panel, (Color){28, 34, 45, 238}, (Color){114, 144, 176, 240}, (Color){20, 25, 36, 240});

    DrawText("Main Menu", (int)heading_row.x + 4, (int)heading_row.y + 2, 28, (Color){214, 226, 240, 255});
    DrawText("Choose action:", (int)heading_row.x + 4, (int)heading_row.y + 28, 18, (Color){170, 192, 218, 255});

    Rectangle monitor_button = UiLayout_GetMenuMonitorButton();
    Rectangle laptop_button = UiLayout_GetMenuLaptopButton();
    Rectangle editor_button = UiLayout_GetMenuEditorButton();
    Rectangle start_button = UiLayout_GetMenuStartButton();
    Rectangle exit_button = UiLayout_GetMenuExitButton();
    bool focus_start = (game->menu_focus_index == 0);
    bool focus_monitor = (game->menu_focus_index == 1);
    bool focus_laptop = (game->menu_focus_index == 2);
    bool focus_editor = (game->menu_focus_index == 3);
    bool focus_exit = (game->menu_focus_index == 4);

    Color monitor_fill = (game->menu_selected_resolution == 0) ? (Color){62, 104, 148, 235} : (Color){48, 64, 86, 220};
    Color laptop_fill = (game->menu_selected_resolution == 1) ? (Color){62, 104, 148, 235} : (Color){48, 64, 86, 220};
    Color focus_color = (Color){226, 236, 248, 245};

    DrawRectangleRounded(start_button, 0.2f, 4, (Color){72, 132, 92, 240});
    DrawRectangleRoundedLinesEx(start_button, 0.2f, 4, focus_start ? 3.0f : 2.0f, focus_start ? focus_color : (Color){156, 214, 174, 230});
    DrawText("Start Game", (int)start_button.x + 20, (int)start_button.y + 9, 22, (Color){236, 248, 240, 255});

    DrawRectangleRounded(monitor_button, 0.12f, 4, monitor_fill);
    DrawRectangleRoundedLinesEx(monitor_button, 0.12f, 4, focus_monitor ? 3.0f : 2.0f, focus_monitor ? focus_color : (Color){130, 164, 198, 230});
    DrawText("Monitor: 1600 x 900 (16:9)", (int)monitor_button.x + 20, (int)monitor_button.y + 9, 22, (Color){230, 238, 248, 255});

    DrawRectangleRounded(laptop_button, 0.12f, 4, laptop_fill);
    DrawRectangleRoundedLinesEx(laptop_button, 0.12f, 4, focus_laptop ? 3.0f : 2.0f, focus_laptop ? focus_color : (Color){130, 164, 198, 230});
    DrawText("Laptop: 1024 x 576 (16:9)", (int)laptop_button.x + 20, (int)laptop_button.y + 9, 22, (Color){230, 238, 248, 255});

    DrawRectangleRounded(editor_button, 0.2f, 4, (Color){62, 92, 132, 235});
    DrawRectangleRoundedLinesEx(editor_button, 0.2f, 4, focus_editor ? 3.0f : 2.0f, focus_editor ? focus_color : (Color){136, 172, 210, 230});
    DrawText("Map Editor [E]", (int)editor_button.x + 20, (int)editor_button.y + 9, 22, (Color){236, 244, 252, 255});

    DrawRectangleRounded(exit_button, 0.2f, 4, (Color){122, 74, 74, 235});
    DrawRectangleRoundedLinesEx(exit_button, 0.2f, 4, focus_exit ? 3.0f : 2.0f, focus_exit ? focus_color : (Color){202, 132, 132, 230});
    DrawText("Exit [X]", (int)exit_button.x + 20, (int)exit_button.y + 9, 22, (Color){246, 228, 228, 255});

    DrawText("Status:", (int)status_row.x + 4, (int)status_row.y + 2, 16, (Color){160, 184, 210, 255});
    DrawText(
        game->render_preview_isometric ? "Preview: Isometric [F8]" : "Preview: Normal [F8]",
        (int)status_row.x + 160,
        (int)status_row.y + 2,
        16,
        (Color){176, 200, 224, 255}
    );
    DrawText(
        game->menu_status,
        (int)status_row.x + 4,
        (int)status_row.y + 20,
        16,
        game->menu_status_error ? (Color){248, 174, 174, 255} : (Color){168, 210, 178, 255}
    );

    Rectangle help_box = (Rectangle){(float)screen_w * 0.5f - 420.0f, (float)screen_h - 42.0f, 840.0f, 30.0f};
    UiBlocks_DrawPanel(help_box, (Color){22, 30, 40, 220}, (Color){90, 120, 154, 220}, (Color){10, 16, 22, 220});
    DrawText("Help: Arrows focus  Enter select  1/2 resolution  E editor  X exit  F10 menu", (int)help_box.x + 12, (int)help_box.y + 8, 14, (Color){176, 198, 224, 255});

    if (game->menu_map_picker_open)
    {
        DrawRectangle(0, 0, screen_w, screen_h, (Color){10, 14, 20, 160});
        UiWindowLayout picker = UiLayout_GetMenuMapPickerWindow();
        UiBlocks_DrawPanel(picker.frame, (Color){25, 32, 42, 248}, (Color){118, 148, 182, 240}, (Color){13, 18, 24, 240});
        DrawText("Select Map", (int)picker.header.x + 24, (int)picker.header.y + 20, 30, (Color){222, 234, 246, 255});
        DrawText("Up/Down select  Enter start  Esc cancel", (int)picker.header.x + 250, (int)picker.header.y + 26, 18, (Color){166, 188, 216, 255});

        Rectangle list_rect = UiLayout_GetMenuMapListRect();
        UiBlocks_DrawPanel(list_rect, (Color){20, 27, 35, 255}, (Color){84, 112, 142, 220}, (Color){9, 13, 18, 240});

        const int visible_rows = 8;
        for (int row = 0; row < visible_rows; ++row)
        {
            Rectangle row_rect = UiLayout_GetMenuMapRowRect(row);
            int map_index = game->menu_map_scroll + row;
            bool in_range = map_index < game->menu_map_count;
            bool selected = in_range && map_index == game->menu_map_selected_index;
            Color row_fill = selected ? (Color){62, 92, 128, 235} : (Color){31, 40, 52, 225};
            Color row_border = selected ? (Color){172, 202, 236, 235} : (Color){84, 112, 142, 210};
            UiBlocks_DrawPanel(row_rect, row_fill, row_border, (Color){12, 16, 23, 230});

            if (in_range)
            {
                DrawText(game->menu_map_stems[map_index], (int)row_rect.x + 12, (int)row_rect.y + 8, 20, (Color){226, 236, 248, 255});
            }
            else
            {
                DrawText("-", (int)row_rect.x + 12, (int)row_rect.y + 8, 20, (Color){95, 112, 130, 255});
            }
        }

        if (game->menu_map_scroll > 0)
        {
            DrawText("...", (int)list_rect.x + (int)list_rect.width - 28, (int)list_rect.y + 6, 18, (Color){172, 192, 216, 255});
        }
        if (game->menu_map_scroll + visible_rows < game->menu_map_count)
        {
            DrawText("...", (int)list_rect.x + (int)list_rect.width - 28, (int)list_rect.y + (int)list_rect.height - 20, 18, (Color){172, 192, 216, 255});
        }

        Rectangle cancel_button = UiLayout_GetMenuMapCancelButton();
        Rectangle start_map_button = UiLayout_GetMenuMapStartButton();
        UiBlocks_DrawButton(cancel_button, "Cancel", "[Esc]", false, false, false);
        UiBlocks_DrawButton(start_map_button, "Start Selected", "[Enter]", false, false, false);
    }
}

void Render_DrawEditorScene(const GameState *game)
{
    int screen_w = UiScale_GetVirtualWidth();
    int screen_h = UiScale_GetVirtualHeight();
    g_editor_projection_mode = Render_EditorProjection(game);
    g_editor_projection_offset = (g_editor_projection_mode == MAP_PROJECTION_ISOMETRIC_DIAMOND)
        ? PreviewProjection_GetIsoOffset(&game->map)
        : (Vector2){0};
    DrawRectangle(0, 0, screen_w, screen_h, (Color){20, 24, 30, 255});
    DrawRectangle(0, 0, screen_w, HUD_TOP_PANEL_HEIGHT, (Color){17, 23, 29, 235});
    DrawRectangle(0, screen_h - HUD_BOTTOM_PANEL_HEIGHT, screen_w, HUD_BOTTOM_PANEL_HEIGHT, (Color){15, 20, 25, 240});
    DrawText("Map Editor", 16, 14, 26, (Color){228, 236, 246, 255});
    DrawText("Tab Tool  F5 Save As  F6 Load  V Validate  H Rule(NoRush)  F8 View  Enter Match  Esc Menu", 210, 18, 18, (Color){175, 198, 224, 255});

    for (int ty = 0; ty < MAP_HEIGHT; ++ty)
    {
        for (int tx = 0; tx < MAP_WIDTH; ++tx)
        {
            if (g_editor_projection_mode == MAP_PROJECTION_ISOMETRIC_DIAMOND &&
                !Render_EditorPlayablePreviewTile(game, tx, ty))
            {
                continue;
            }

            Vector2 tile_pos = Render_EditorTileOrigin(game, tx, ty);
            int x = (int)tile_pos.x;
            int y = (int)tile_pos.y;

            Color base = (Color){70, 88, 70, 255};
            unsigned char terrain = game->map.terrain_type[ty][tx];
            if (terrain == MAP_TERRAIN_DIRT) base = (Color){96, 80, 56, 255};
            if (terrain == MAP_TERRAIN_WATER) base = (Color){48, 88, 132, 255};
            if (terrain == MAP_TERRAIN_CLIFF) base = (Color){94, 94, 106, 255};

            Render_EditorDrawTerrainCell(game, tx, ty, base, (Color){52, 62, 76, 170});

            if (!Map_IsWalkableStatic(&game->map, tx, ty))
            {
                DrawLine(x + 3, y + 3, x + TILE_SIZE - 3, y + TILE_SIZE - 3, (Color){220, 90, 90, 220});
                DrawLine(x + TILE_SIZE - 3, y + 3, x + 3, y + TILE_SIZE - 3, (Color){220, 90, 90, 220});
            }
            if (!Map_IsBuildableStatic(&game->map, tx, ty))
            {
                DrawRectangleLinesEx((Rectangle){(float)x + 2, (float)y + 2, TILE_SIZE - 4.0f, TILE_SIZE - 4.0f}, 2.0f, (Color){255, 173, 71, 210});
            }
            if ((game->map.terrain_flags[ty][tx] & MAP_TILEFLAG_RESOURCE_ALLOWED) == 0)
            {
                DrawCircle(x + TILE_SIZE - 6, y + 6, 3.0f, (Color){182, 120, 220, 225});
            }
            if (game->map.move_cost[ty][tx] > 1)
            {
                char cost_text[8];
                snprintf(cost_text, sizeof(cost_text), "%d", (int)game->map.move_cost[ty][tx]);
                DrawText(cost_text, x + 3, y + TILE_SIZE - 13, 10, (Color){245, 230, 120, 240});
            }
        }
    }

    for (int i = 0; i < game->map.resource_spawn_count; ++i)
    {
        const MapResourceSpawn *spawn = &game->map.resource_spawns[i];
        Color c = (Color){70, 170, 90, 230};
        if (spawn->type == RESOURCE_TYPE_WOOD) c = (Color){130, 96, 58, 230};
        if (spawn->type == RESOURCE_TYPE_STONE) c = (Color){170, 170, 170, 230};
        if (spawn->type == RESOURCE_TYPE_GOLD) c = (Color){212, 182, 72, 230};
        Vector2 center = Render_EditorTileCenter(game, spawn->tx, spawn->ty);
        int center_x = (int)center.x;
        int center_y = (int)center.y;
        DrawCircle(center_x, center_y, 8.0f, c);

        char amount_text[16];
        snprintf(amount_text, sizeof(amount_text), "%d", spawn->amount);
        int amount_font_size = 9;
        int amount_w = MeasureText(amount_text, amount_font_size);
        int amount_x = center_x - amount_w / 2;
        int amount_y = center_y + 9;
        DrawText(amount_text, amount_x + 1, amount_y + 1, amount_font_size, (Color){16, 18, 22, 220});
        DrawText(amount_text, amount_x, amount_y, amount_font_size, (Color){236, 242, 248, 235});
    }

    for (int i = 0; i < game->map.player_start_count; ++i)
    {
        const MapPlayerStart *start = &game->map.player_starts[i];
        Color c = (start->player_slot == 0) ? (Color){90, 170, 255, 230} : (Color){230, 90, 90, 230};
        Vector2 tile_pos = Render_EditorTileOrigin(game, start->tx, start->ty);
        int x = (int)tile_pos.x;
        int y = (int)tile_pos.y;
        DrawRectangleLinesEx((Rectangle){(float)x + 3, (float)y + 3, TILE_SIZE - 6.0f, TILE_SIZE - 6.0f}, 2.0f, c);
    }

    for (int i = 0; i < game->map.script_object_count; ++i)
    {
        const MapScriptObject *obj = &game->map.script_objects[i];
        Vector2 center = Render_EditorTileCenter(game, obj->tx, obj->ty);
        int cx = (int)center.x;
        int cy = (int)center.y;
        Color c = (Color){160, 200, 255, 235};
        const char *label = "W";
        if (obj->type == MAP_SCRIPT_OBJECT_TRIGGER_ZONE)
        {
            c = (Color){242, 170, 92, 235};
            label = "T";
            DrawRectangleLinesEx((Rectangle){(float)cx - 8, (float)cy - 8, 16.0f, 16.0f}, 2.0f, c);
        }
        else if (obj->type == MAP_SCRIPT_OBJECT_AMBIENT_SPAWNER)
        {
            c = (Color){198, 132, 236, 235};
            label = "S";
            DrawCircleLines(cx, cy, 8.0f, c);
        }
        else
        {
            DrawCircle(cx, cy, 4.0f, c);
        }
        DrawText(label, cx - 4, cy - 18, 12, c);
    }

    Vector2 raw_mouse = GetMousePosition();
    if (UiScale_IsInViewport(raw_mouse))
    {
        Vector2 mouse = UiScale_ScreenToVirtual(raw_mouse);
        if (!UiLayout_IsPointOverHud(mouse))
        {
            Vector2 tile = Map_WorldToTileProjected(mouse.x, mouse.y, Render_EditorProjection(game));
            int tx = (int)tile.x;
            int ty = (int)tile.y;
            if (Map_IsInside(&game->map, tx, ty))
            {
                Vector2 tile_pos = Render_EditorTileOrigin(game, tx, ty);
                int x = (int)tile_pos.x;
                int y = (int)tile_pos.y;
                Color hover = (Color){160, 220, 255, 230};
                if (game->editor.tool == EDITOR_TOOL_PLAYER_START)
                {
                    hover = (game->editor.player_slot == 0)
                        ? (Color){90, 170, 255, 230}
                        : (Color){230, 90, 90, 230};
                }
                DrawRectangleLinesEx((Rectangle){(float)x, (float)y, TILE_SIZE, TILE_SIZE}, 2.0f, hover);
            }
        }
    }

    Rectangle bottom_panel = (Rectangle){14.0f, (float)screen_h - HUD_BOTTOM_PANEL_HEIGHT + 12.0f, (float)screen_w - 28.0f, HUD_BOTTOM_PANEL_HEIGHT - 24.0f};
    UiBlocks_DrawPanel(bottom_panel, (Color){29, 36, 44, 248}, (Color){110, 136, 164, 230}, (Color){15, 20, 26, 240});

    Rectangle stack_root = UiContainer_Pad(bottom_panel, 10.0f);
    UiContainer stack = UiContainer_MakeVertical(stack_root, 3, 8.0f);
    Rectangle file_container = UiContainer_GetSlot(&stack, 0);
    Rectangle tool_container = UiContainer_GetSlot(&stack, 1);
    Rectangle metadata_container = UiContainer_GetSlot(&stack, 2);

    UiBlocks_DrawPanel(file_container, (Color){24, 31, 40, 255}, (Color){96, 132, 164, 220}, (Color){8, 13, 18, 235});
    UiBlocks_DrawPanel(tool_container, (Color){24, 31, 40, 255}, (Color){96, 132, 164, 220}, (Color){8, 13, 18, 235});
    UiBlocks_DrawPanel(metadata_container, (Color){24, 31, 40, 255}, (Color){96, 132, 164, 220}, (Color){8, 13, 18, 235});

    Rectangle file_inner = UiContainer_Pad(file_container, 8.0f);
    Rectangle name_box = file_inner;
    if (name_box.height > 32.0f)
    {
        name_box.height = 32.0f;
    }
    UiBlocks_DrawPanel(name_box, (Color){20, 27, 34, 255}, (Color){96, 132, 164, 220}, (Color){8, 13, 18, 235});
    DrawText("Map file:", (int)name_box.x + 8, (int)name_box.y + 6, 18, (Color){200, 220, 240, 255});
    DrawText("maps/", (int)name_box.x + 88, (int)name_box.y + 6, 18, (Color){180, 205, 232, 255});
    const char *stem = game->editor.map_name_box.text;
    int stem_x = (int)name_box.x + 140;
    int stem_y = (int)name_box.y + 6;
    DrawText(stem, stem_x, stem_y, 18, (Color){235, 244, 252, 255});
    int stem_w = MeasureText(stem, 18);
    DrawText(".map", stem_x + stem_w + 2, stem_y, 18, (Color){180, 205, 232, 255});
    if (game->editor.map_name_box.active && (((int)(GetTime() * 2.0f)) % 2 == 0))
    {
        DrawRectangle(stem_x + stem_w + 1, stem_y + 2, 2, 17, (Color){240, 248, 255, 255});
    }
    DrawText(
        game->editor.dirty ? "[unsaved]" : "[saved]",
        (int)name_box.x + (int)name_box.width - 102,
        (int)name_box.y + 6,
        18,
        game->editor.dirty ? (Color){252, 210, 130, 255} : (Color){164, 228, 176, 255}
    );
    DrawText(
        game->editor.io_status,
        (int)file_container.x + 8,
        (int)file_container.y + 42,
        16,
        game->editor.io_status_error ? (Color){255, 170, 170, 255} : (Color){166, 224, 184, 255}
    );

    char line0[256];
    snprintf(
        line0,
        sizeof(line0),
        "Tool: %s",
        Render_EditorToolName(game->editor.tool)
    );
    int tool_text_x = (int)tool_container.x + 10;
    int tool_text_y = (int)tool_container.y + 8;
    DrawText(line0, tool_text_x, tool_text_y, 20, (Color){226, 236, 248, 255});
    DrawText(
        game->render_preview_isometric ? "Preview: Isometric [F8]" : "Preview: Normal [F8]",
        tool_text_x + 220,
        tool_text_y + 2,
        16,
        (Color){206, 220, 236, 255}
    );

    if (game->editor.tool == EDITOR_TOOL_TERRAIN)
    {
        DrawText("Terrain tool: 1 Grass  2 Dirt  3 Water  4 Cliff  |  LMB Paint  RMB Reset to Grass", tool_text_x, tool_text_y + 26, 18, (Color){184, 206, 228, 255});
    }
    else if (game->editor.tool == EDITOR_TOOL_FLAGS)
    {
        DrawText("Flags tool: W Walkable  B Buildable  R ResourceAllowed  |  LMB Apply  RMB Reset defaults", tool_text_x, tool_text_y + 26, 18, (Color){184, 206, 228, 255});
        DrawText("Legend: red X = not walkable, orange border = not buildable, purple dot = resource not allowed", tool_text_x, tool_text_y + 48, 18, (Color){184, 206, 228, 255});
    }
    else if (game->editor.tool == EDITOR_TOOL_MOVE_COST)
    {
        char cost_line[160];
        snprintf(cost_line, sizeof(cost_line), "Move cost tool: current cost %d  |  +/- change  LMB Apply  RMB Reset to 1", game->editor.move_cost);
        DrawText(cost_line, tool_text_x, tool_text_y + 26, 18, (Color){184, 206, 228, 255});
        DrawText("Yellow number in a tile means movement is slower there.", tool_text_x, tool_text_y + 48, 18, (Color){184, 206, 228, 255});
    }
    else if (game->editor.tool == EDITOR_TOOL_PLAYER_START)
    {
        char start_line[180];
        snprintf(start_line, sizeof(start_line), "Player start tool: slot %d (P to change)  |  LMB Set start  RMB Remove start on tile", game->editor.player_slot);
        DrawText(start_line, tool_text_x, tool_text_y + 26, 18, (Color){184, 206, 228, 255});
    }
    else if (game->editor.tool == EDITOR_TOOL_RESOURCE_SPAWN)
    {
        char resource_line[220];
        snprintf(
            resource_line,
            sizeof(resource_line),
            "Resource tool: type %s (1-4) amount %d (+/-)  |  LMB Place/Update  RMB Remove",
            Resource_TypeShortName(game->editor.resource_type),
            game->editor.resource_amount
        );
        DrawText(resource_line, tool_text_x, tool_text_y + 26, 18, (Color){184, 206, 228, 255});
    }
    else if (game->editor.tool == EDITOR_TOOL_SCRIPT_OBJECT)
    {
        char script_line[220];
        snprintf(
            script_line,
            sizeof(script_line),
            "Script tool: type %d (1 Waypoint 2 Trigger 3 Spawner) param %d (+/-)  |  LMB Place/Update  RMB Remove",
            game->editor.script_object_type + 1,
            game->editor.script_object_param
        );
        DrawText(script_line, tool_text_x, tool_text_y + 26, 18, (Color){184, 206, 228, 255});
    }

    char metadata_line[220];
    snprintf(
        metadata_line,
        sizeof(metadata_line),
        "Map metadata: name '%s' size %dx%d fixed  rule NoRush:%s",
        game->map.header.name,
        game->map.header.width,
        game->map.header.height,
        (game->map.header.rule_flags & MAP_RULE_NO_RUSH) ? "on" : "off"
    );
    DrawText(metadata_line, (int)metadata_container.x + 10, (int)metadata_container.y + 10, 16, (Color){184, 206, 228, 255});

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
