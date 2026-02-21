/*
    Render module visualizes current simulation state.

    It reads from GameState.
    It does NOT modify simulation.
*/

#include <stdio.h>
#include <math.h>
#include "raylib.h"
#include "palette.h"
#include "render.h"
#include "../game/constants.h"
#include "../game/ui_layout.h"
#include "../game/ui_scale.h"
#include "../core/coords.h"

static void RenderTileCoordinates(int tx, int ty, int wx, int wy, int tile_size);
static void Render_DrawSelectionBox(const SelectionBox *selection);
static void Render_DrawBuildings(const GameState *game);
static void Render_DrawBuildPreview(const GameState *game);
static void Render_DrawResources(const GameState *game);
static void Render_DrawHud(const GameState *game);
static void Render_DrawSceneSwitchButton(const GameState *game);
static void Render_DrawMenuScene(const GameState *game);
static void Render_DrawTechScene(const GameState *game);
static void Render_DrawOptionsScene(const GameState *game);
static void Render_DrawGameOverScene(const GameState *game);
static void Render_DrawBevelPanel(Rectangle rect, Color fill, Color light, Color dark);
static void Render_DrawBevelButton(Rectangle rect, const char *label, bool active, bool disabled, bool hovered);
static Color Render_ColorForResourceType(ResourceType type);
static Color Render_ColorForUnitState(const Unit *unit);
static void Render_DrawCommandFeedback(const GameState *game);
static void Render_DrawMinimap(const GameState *game);


void Render_Draw(GameState *game)
{
    if (game->active_scene == SCENE_MENU)
    {
        Render_DrawMenuScene(game);
        return;
    }

    if (game->active_scene == SCENE_TECH)
    {
        Render_DrawTechScene(game);
        return;
    }
    if (game->active_scene == SCENE_OPTIONS)
    {
        Render_DrawOptionsScene(game);
        return;
    }
    if (game->active_scene == SCENE_GAME_OVER)
    {
        Render_DrawGameOverScene(game);
        return;
    }

    bool render_debug_show_coordinates = false;
    int map_pixel_width = MAP_WIDTH * TILE_SIZE;
    int map_pixel_height = MAP_HEIGHT * TILE_SIZE;
    int screen_width = UiScale_GetVirtualWidth();
    int screen_height = UiScale_GetVirtualHeight();

    DrawRectangle(WORLD_ORIGIN_X, WORLD_ORIGIN_Y, map_pixel_width, map_pixel_height, (Color){44, 39, 35, 255});
    DrawRectangle(0, 0, screen_width, HUD_TOP_PANEL_HEIGHT, (Color){18, 24, 30, 230});
    DrawRectangle(
        0,
        screen_height - HUD_BOTTOM_PANEL_HEIGHT,
        screen_width,
        HUD_BOTTOM_PANEL_HEIGHT,
        (Color){16, 21, 27, 235}
    );
    DrawLine(0, HUD_TOP_PANEL_HEIGHT, screen_width, HUD_TOP_PANEL_HEIGHT, (Color){70, 90, 110, 220});
    DrawLine(
        0,
        screen_height - HUD_BOTTOM_PANEL_HEIGHT,
        screen_width,
        screen_height - HUD_BOTTOM_PANEL_HEIGHT,
        (Color){70, 90, 110, 220}
    );

    // Draw tile grid
    for (int y = 0; y < MAP_HEIGHT; y++)
    {
        for (int x = 0; x < MAP_WIDTH; x++)
        {
            int world_x = x * TILE_SIZE;
            int world_y = WORLD_ORIGIN_Y + y * TILE_SIZE;
            world_x += WORLD_ORIGIN_X;

            DrawRectangleLines(
                world_x,
                world_y,
                TILE_SIZE,
                TILE_SIZE,
                PALETTE_GRID
            );
            if (render_debug_show_coordinates)
            {
                RenderTileCoordinates(x, y, world_x, world_y, TILE_SIZE);
            }
        }
    }

    Render_DrawResources(game);
    Render_DrawBuildings(game);

    // Draw units
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *u = &game->units[i];
        if (!u->active)
        {
            continue;
        }

        Color base_color = (u->owner_id == 0) ? PALETTE_UNIT : (Color){195, 70, 70, 255};
        Color unit_color = (u->selected && u->owner_id == 0) ? (Color){255, 210, 90, 255} : base_color;

        DrawCircle(
            WORLD_ORIGIN_X + u->wx + TILE_SIZE / 2,
            WORLD_ORIGIN_Y + u->wy + TILE_SIZE / 2,
            TILE_SIZE / 3,
            unit_color
        );

        if (u->selected && u->owner_id == 0)
        {
            DrawCircleLines(
                WORLD_ORIGIN_X + u->wx + TILE_SIZE / 2,
                WORLD_ORIGIN_Y + u->wy + TILE_SIZE / 2,
                TILE_SIZE / 3 + 3,
                (Color){255, 245, 180, 255}
            );
        }

        int hp_bar_width = TILE_SIZE - 8;
        int hp_x = WORLD_ORIGIN_X + (int)u->wx + 4;
        int hp_y = WORLD_ORIGIN_Y + (int)u->wy - 6;
        float hp_ratio = (u->max_health > 0) ? ((float)u->health / (float)u->max_health) : 0.0f;
        if (hp_ratio < 0.0f) hp_ratio = 0.0f;
        if (hp_ratio > 1.0f) hp_ratio = 1.0f;
        DrawRectangle(hp_x, hp_y, hp_bar_width, 4, (Color){55, 25, 25, 220});
        DrawRectangle(hp_x, hp_y, (int)(hp_bar_width * hp_ratio), 4, (Color){75, 220, 90, 220});
        DrawCircle(
            WORLD_ORIGIN_X + u->wx + TILE_SIZE / 2 + TILE_SIZE / 4,
            WORLD_ORIGIN_Y + u->wy + TILE_SIZE / 2 - TILE_SIZE / 4,
            3,
            Render_ColorForUnitState(u)
        );
    }

    if (game->selection_box.active)
    {
        Render_DrawSelectionBox(&game->selection_box);
    }

    if (game->build_mode_enabled)
    {
        Render_DrawBuildPreview(game);
    }

    Render_DrawCommandFeedback(game);
    Render_DrawHud(game);
    Render_DrawMinimap(game);
}

static void RenderTileCoordinates(int tx, int ty, int wx, int wy, int tile_size)
{
    char buffer[16];

    snprintf(buffer, sizeof(buffer), "%d,%d", tx, ty);

    int font_size = tile_size / 5;
    if (font_size < 8)
        font_size = 8;

    int text_width = MeasureText(buffer, font_size);
    int text_x = wx + (tile_size - text_width) / 2;
    int text_y = wy + (tile_size - font_size) / 2;

    DrawText(buffer, text_x, text_y, font_size, PALETTE_COORD_TEXT);
}

void Render_DrawPathDebug(const GameState *game)
{
    if (!game->debug_draw_pathfinding || game->debug_last_path.length <= 0)
        return;

    const Path *path = &game->debug_last_path;

    for (int ty = 0; ty < MAP_HEIGHT; ++ty)
    {
        for (int tx = 0; tx < MAP_WIDTH; ++tx)
        {
            int index = ty * MAP_WIDTH + tx;

            Vector2 pos = Map_TileToWorld(tx, ty);

            if (path->debug_closed[index])
            {
                DrawRectangle(
                    pos.x,
                    pos.y,
                    TILE_SIZE,
                    TILE_SIZE,
                    (Color){255, 0, 0, 80}
                );
            }

            if (path->debug_open[index])
            {
                DrawRectangle(
                    pos.x,
                    pos.y,
                    TILE_SIZE,
                    TILE_SIZE,
                    (Color){0, 0, 255, 80}
                );
            }

            if (path->debug_in_path[index])
            {
                DrawRectangle(
                    pos.x,
                    pos.y,
                    TILE_SIZE,
                    TILE_SIZE,
                    (Color){0, 255, 0, 120}
                );
            }
        }
    }
}

static void Render_DrawSelectionBox(const SelectionBox *selection)
{
    int x0 = selection->start_x;
    int y0 = selection->start_y;
    int x1 = selection->end_x;
    int y1 = selection->end_y;
    int rx = x0 < x1 ? x0 : x1;
    int ry = y0 < y1 ? y0 : y1;
    int rw = x0 < x1 ? (x1 - x0) : (x0 - x1);
    int rh = y0 < y1 ? (y1 - y0) : (y0 - y1);

    DrawRectangle(rx, ry, rw, rh, (Color){110, 210, 255, 45});
    DrawRectangleLines(rx, ry, rw, rh, (Color){110, 210, 255, 230});
}

static void Render_DrawBuildings(const GameState *game)
{
    for (int i = 0; i < game->building_count; ++i)
    {
        const Building *building = &game->buildings[i];
        if (!building->active)
        {
            continue;
        }

        int world_x = WORLD_ORIGIN_X + building->tx * TILE_SIZE;
        int world_y = WORLD_ORIGIN_Y + building->ty * TILE_SIZE;
        int width = building->width * TILE_SIZE;
        int height = building->height * TILE_SIZE;
        Color fill = (building->owner_id == 0) ? (Color){150, 105, 65, 255} : (Color){145, 80, 80, 255};
        Color border = (building->owner_id == 0) ? (Color){95, 65, 38, 255} : (Color){95, 40, 40, 255};

        if (building->under_construction)
        {
            fill.a = 140;
            border = (Color){220, 180, 70, 255};
        }

        DrawRectangle(world_x, world_y, width, height, fill);
        DrawRectangleLinesEx((Rectangle){world_x, world_y, width, height}, 2.0f, border);

        if (building->type == BUILDING_TYPE_TOWN_CENTER)
        {
            Vector2 roof[3] = {
                {(float)world_x + width * 0.5f, (float)world_y + 4.0f},
                {(float)world_x + 6.0f, (float)world_y + height * 0.45f},
                {(float)world_x + width - 6.0f, (float)world_y + height * 0.45f}
            };
            DrawTriangle(roof[0], roof[1], roof[2], (Color){184, 126, 84, building->under_construction ? 140 : 255});
            DrawRectangle(world_x + width / 2 - 5, world_y + height / 2, 10, height / 2 - 4, (Color){105, 76, 48, 255});
        }
        else if (building->type == BUILDING_TYPE_HOUSE)
        {
            DrawTriangle(
                (Vector2){(float)world_x + width * 0.5f, (float)world_y + 6.0f},
                (Vector2){(float)world_x + 6.0f, (float)world_y + height * 0.5f},
                (Vector2){(float)world_x + width - 6.0f, (float)world_y + height * 0.5f},
                (Color){201, 83, 70, building->under_construction ? 140 : 255}
            );
            DrawRectangle(world_x + width - 12, world_y + 8, 5, 10, (Color){84, 62, 50, 255});
        }
        else if (building->type == BUILDING_TYPE_STORAGE_PIT)
        {
            DrawCircle(world_x + width / 2, world_y + height / 2, (float)(width < height ? width : height) * 0.28f, (Color){92, 74, 52, building->under_construction ? 140 : 255});
            DrawCircleLines(world_x + width / 2, world_y + height / 2, (float)(width < height ? width : height) * 0.28f, (Color){58, 44, 30, 255});
            DrawLine(world_x + 7, world_y + 7, world_x + width - 7, world_y + height - 7, (Color){130, 104, 72, 220});
        }

        const char *label = "";
        if (building->type == BUILDING_TYPE_TOWN_CENTER) label = "TC";
        if (building->type == BUILDING_TYPE_HOUSE) label = "H";
        if (building->type == BUILDING_TYPE_STORAGE_PIT) label = "SP";
        int label_size = 12;
        int label_w = MeasureText(label, label_size);
        DrawRectangle(world_x + 2, world_y + 2, label_w + 6, label_size + 2, (Color){24, 20, 16, 200});
        DrawText(label, world_x + 5, world_y + 3, label_size, (Color){241, 221, 183, 255});

        if (game->selected_building_id == i)
        {
            DrawRectangleLinesEx((Rectangle){world_x - 2, world_y - 2, width + 4, height + 4}, 2.0f, (Color){120, 210, 255, 255});
        }

        if (building->under_construction && building->build_time_seconds > 0.0f)
        {
            float ratio = building->build_progress_seconds / building->build_time_seconds;
            if (ratio < 0.0f) ratio = 0.0f;
            if (ratio > 1.0f) ratio = 1.0f;
            int bar_w = width - 6;
            int bar_x = world_x + 3;
            int bar_y = world_y + height / 2 - 2;
            DrawRectangle(bar_x, bar_y, bar_w, 4, (Color){60, 45, 35, 200});
            DrawRectangle(bar_x, bar_y, (int)(bar_w * ratio), 4, (Color){230, 200, 90, 235});
        }

        if (building->has_rally_point && !building->under_construction)
        {
            int sx = world_x + width / 2;
            int sy = world_y + height / 2;
            int rx = WORLD_ORIGIN_X + building->rally_tx * TILE_SIZE + TILE_SIZE / 2;
            int ry = WORLD_ORIGIN_Y + building->rally_ty * TILE_SIZE + TILE_SIZE / 2;
            DrawLine(sx, sy, rx, ry, (Color){120, 210, 255, 180});
            DrawCircleLines(rx, ry, 6.0f, (Color){120, 210, 255, 220});
        }
    }
}

static void Render_DrawResources(const GameState *game)
{
    for (int i = 0; i < game->resource_count; ++i)
    {
        const ResourceNode *resource = &game->resources[i];
        if (!resource->active)
        {
            continue;
        }

        int world_x = WORLD_ORIGIN_X + resource->tx * TILE_SIZE;
        int world_y = WORLD_ORIGIN_Y + resource->ty * TILE_SIZE;
        DrawRectangle(
            world_x + 4,
            world_y + 4,
            TILE_SIZE - 8,
            TILE_SIZE - 8,
            Render_ColorForResourceType(resource->type)
        );

        char amount_text[20];
        snprintf(
            amount_text,
            sizeof(amount_text),
            "%s:%d",
            Resource_TypeShortName(resource->type),
            resource->amount
        );
        DrawText(amount_text, world_x + 4, world_y + 6, 10, (Color){220, 255, 220, 255});
    }
}

static void Render_DrawBuildPreview(const GameState *game)
{
    const BuildingBlueprint *blueprint = Building_GetBlueprint(game->selected_build_type);
    if (!blueprint)
    {
        return;
    }

    Vector2 screen_mouse = GetMousePosition();
    if (!UiScale_IsInViewport(screen_mouse))
    {
        return;
    }

    Vector2 mouse = UiScale_ScreenToVirtual(screen_mouse);
    Vector2 tile = Map_WorldToTile(mouse.x, mouse.y);
    int tx = (int)tile.x;
    int ty = (int)tile.y;
    if (!Map_IsInside(&game->map, tx, ty))
    {
        return;
    }
    int world_x = WORLD_ORIGIN_X + tx * TILE_SIZE;
    int world_y = WORLD_ORIGIN_Y + ty * TILE_SIZE;
    int width = blueprint->width * TILE_SIZE;
    int height = blueprint->height * TILE_SIZE;
    bool valid = GameState_CanPlaceBuilding(game, tx, ty, blueprint->width, blueprint->height) &&
                 GameState_CanAfford(game, 0, &blueprint->cost) &&
                 (blueprint->prerequisite_type == BUILDING_PREREQ_NONE ||
                  GameState_HasBuildingType(game, 0, (BuildingType)blueprint->prerequisite_type, true));
    Color fill = valid ? (Color){40, 210, 110, 75} : (Color){220, 60, 60, 75};
    Color border = valid ? (Color){55, 230, 130, 220} : (Color){230, 75, 75, 220};

    DrawRectangle(world_x, world_y, width, height, fill);
    DrawRectangleLinesEx((Rectangle){world_x, world_y, width, height}, 2.0f, border);
}

static void Render_DrawHud(const GameState *game)
{
    const int screen_width = UiScale_GetVirtualWidth();
    const int top_y = 10;
    const int bottom_y = UiLayout_GetBottomPanelY();
    const Rectangle minimap = UiLayout_GetMinimapRect();
    const Rectangle command_panel = UiLayout_GetCommandPanelRect();
    const Vector2 raw_mouse = GetMousePosition();
    const Vector2 mouse = UiScale_ScreenToVirtual(raw_mouse);
    const bool mouse_in_view = UiScale_IsInViewport(raw_mouse);

    // Top status strip.
    char stockpile_text[128];
    snprintf(
        stockpile_text,
        sizeof(stockpile_text),
        "P0 F:%d W:%d S:%d G:%d Pop:%d/%d",
        game->players[0].stockpile.food,
        game->players[0].stockpile.wood,
        game->players[0].stockpile.stone,
        game->players[0].stockpile.gold,
        game->players[0].population_used,
        game->players[0].population_cap
    );
    Render_DrawBevelPanel((Rectangle){10.0f, 8.0f, 640.0f, 38.0f}, (Color){49, 37, 24, 240}, (Color){167, 138, 94, 255}, (Color){24, 18, 12, 255});
    DrawText(stockpile_text, 20, top_y + 4, 22, (Color){242, 225, 186, 255});
    Render_DrawSceneSwitchButton(game);

    int enemies_alive = 0;
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (unit->active && unit->owner_id != 0)
        {
            enemies_alive++;
        }
    }
    char ai_text[72];
    snprintf(ai_text, sizeof(ai_text), "Enemies: %d", enemies_alive);
    Render_DrawBevelPanel((Rectangle){(float)(screen_width - 230), 8.0f, 220.0f, 38.0f}, (Color){49, 37, 24, 240}, (Color){167, 138, 94, 255}, (Color){24, 18, 12, 255});
    DrawText(ai_text, screen_width - 220, top_y + 10, 18, (Color){235, 190, 170, 255});

    Render_DrawBevelPanel(minimap, (Color){37, 31, 25, 255}, (Color){137, 112, 82, 255}, (Color){18, 14, 10, 255});
    Render_DrawBevelPanel(command_panel, (Color){37, 31, 25, 255}, (Color){137, 112, 82, 255}, (Color){18, 14, 10, 255});

    // Bottom command strip.
    const int mini_x = (int)minimap.x;
    const int mini_y = (int)minimap.y;
    const int info_x = (int)(minimap.x + minimap.width + 14.0f);
    const int info_w = screen_width - info_x - 12;
    int y = bottom_y + 18;

    if (game->build_mode_enabled)
    {
        const BuildingBlueprint *bp = Building_GetBlueprint(game->selected_build_type);
        if (bp)
        {
            char build_text[220];
            snprintf(
                build_text,
                sizeof(build_text),
                "Build Mode (B): Type:%d [1/2] Cost F:%d W:%d S:%d G:%d Time:%.1fs",
                (int)bp->type,
                bp->cost.food,
                bp->cost.wood,
                bp->cost.stone,
                bp->cost.gold,
                bp->build_time_seconds
            );
            DrawText(build_text, info_x, y, 15, (Color){255, 220, 140, 255});
            y += 20;
            DrawText(Building_TypePurpose(bp->type), info_x, y, 14, (Color){220, 205, 165, 230});
            y += 18;
            DrawText("RMB in build mode: cancel own construction site", info_x, y, 14, (Color){255, 210, 150, 230});
            y += 22;
        }
    }

    int selected_count = 0;
    int selected_carry_total = 0;
    int selected_food = 0;
    int selected_wood = 0;
    int selected_stone = 0;
    int selected_gold = 0;
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (unit->active && unit->selected && unit->owner_id == 0)
        {
            selected_count++;
            selected_carry_total += unit->carry_amount;
            switch (unit->carry_resource_type)
            {
                case RESOURCE_TYPE_FOOD: selected_food += unit->carry_amount; break;
                case RESOURCE_TYPE_WOOD: selected_wood += unit->carry_amount; break;
                case RESOURCE_TYPE_STONE: selected_stone += unit->carry_amount; break;
                case RESOURCE_TYPE_GOLD: selected_gold += unit->carry_amount; break;
                case RESOURCE_TYPE_NONE:
                default: break;
            }
        }
    }

    if (game->selected_building_id >= 0 && game->selected_building_id < game->building_count)
    {
        const Building *b = &game->buildings[game->selected_building_id];
        if (b->active)
        {
            char selected_building_text[220];
            snprintf(
                selected_building_text,
                sizeof(selected_building_text),
                "Building #%d %s %s Queue:%d",
                b->id,
                Building_TypeName(b->type),
                b->under_construction ? "Constructing" : "Completed",
                b->training_queue_count
            );
            DrawText(selected_building_text, info_x, y, 18, (Color){210, 225, 245, 255});
            y += 20;
            DrawText(Building_TypePurpose(b->type), info_x, y, 14, (Color){188, 208, 229, 240});
            y += 16;

            if (b->training_queue_count > 0)
            {
                UnitType active_type = b->training_queue[0];
                const UnitTemplate *active_template = Unit_GetTemplate(active_type);
                float train_time_seconds = active_template ? active_template->train_time_seconds : 1.0f;
                float ratio = b->training_progress_seconds / train_time_seconds;
                if (ratio < 0.0f) ratio = 0.0f;
                if (ratio > 1.0f) ratio = 1.0f;
                DrawRectangle(info_x, y, info_w, 10, (Color){35, 45, 60, 220});
                DrawRectangle(info_x, y, (int)(info_w * ratio), 10, (Color){100, 190, 255, 230});
                y += 14;

                char queue_text[180];
                snprintf(
                    queue_text,
                    sizeof(queue_text),
                    "Active: %s  Pending:%d",
                    Unit_TypeName(active_type),
                    b->training_queue_count - 1
                );
                DrawText(queue_text, info_x, y, 14, (Color){190, 220, 255, 240});
                y += 20;
            }

            if (b->type == BUILDING_TYPE_TOWN_CENTER && !b->under_construction)
            {
                const UnitTemplate *villager = Unit_GetTemplate(UNIT_TYPE_VILLAGER);
                ResourceStockpile cost = villager ? villager->train_cost : (ResourceStockpile){0};
                int population_cost = villager ? villager->population_cost : 1;
                float train_time_seconds = villager ? villager->train_time_seconds : 0.0f;

                bool can_train = GameState_CanSpawnUnitForPlayer(game, b->owner_id, population_cost) &&
                                 GameState_CanAfford(game, b->owner_id, &cost) &&
                                 b->training_queue_count < BUILDING_TRAIN_QUEUE_MAX &&
                                 game->unit_count < MAX_UNITS;
                const char *reason = "Ready";
                if (game->unit_count >= MAX_UNITS)
                    reason = "Disabled: Unit cap reached";
                else if (b->training_queue_count >= BUILDING_TRAIN_QUEUE_MAX)
                    reason = "Disabled: Queue full";
                else if (!GameState_CanSpawnUnitForPlayer(game, b->owner_id, population_cost))
                    reason = "Disabled: Pop cap reached";
                else if (!GameState_CanAfford(game, b->owner_id, &cost))
                    reason = "Disabled: Not enough resources";

                char train_text[220];
                snprintf(
                    train_text,
                    sizeof(train_text),
                    "Q Train %s (F:%d W:%d S:%d G:%d, %.1fs): %s",
                    Unit_TypeName(UNIT_TYPE_VILLAGER),
                    cost.food,
                    cost.wood,
                    cost.stone,
                    cost.gold,
                    train_time_seconds,
                    can_train ? "Ready" : reason
                );
                DrawText(train_text, info_x, y, 14, can_train ? (Color){120, 240, 140, 255} : (Color){255, 170, 140, 255});
                y += 20;
                DrawText("RMB sets rally point", info_x, y, 14, (Color){150, 210, 255, 240});
                y += 20;
            }
        }
    }

    char carry_text[220];
    snprintf(
        carry_text,
        sizeof(carry_text),
        "Selected: %d  Carry:%d (F:%d W:%d S:%d G:%d)",
        selected_count,
        selected_carry_total,
        selected_food,
        selected_wood,
        selected_stone,
        selected_gold
    );
    DrawText(carry_text, info_x, bottom_y + HUD_BOTTOM_PANEL_HEIGHT - 38, 14, (Color){220, 220, 220, 255});

    if (game->players[0].defeated)
    {
        DrawText("Alert: Player 0 Defeated", 520, top_y + 8, 20, (Color){255, 120, 120, 255});
    }
    else if (game->player_count > 1 && game->players[1].defeated)
    {
        DrawText("Alert: Enemy Defeated", 520, top_y + 8, 20, (Color){120, 255, 150, 255});
    }

    if (game->debug_show_tuning)
    {
        ResourceType selected = game->debug_tuning_resource_type;
        int gather_rate = 0;
        if (selected > RESOURCE_TYPE_NONE && selected < RESOURCE_TYPE_COUNT)
            gather_rate = game->economy.gather_per_cycle[selected];

        char tuning_line1[128];
        snprintf(
            tuning_line1,
            sizeof(tuning_line1),
            "Tuning [%s] Gather:%d CarryCap:%d",
            Resource_TypeShortName(selected),
            gather_rate,
            game->economy.unit_carry_capacity
        );
        DrawText(tuning_line1, 12, bottom_y - 28, 16, (Color){170, 220, 255, 255});
    }

    DrawText("MINIMAP", mini_x + 6, mini_y - 14, 14, (Color){206, 188, 151, 230});

    bool can_train_button = !game->build_mode_enabled && game->selected_building_id >= 0;
    for (int i = 0; i < 6; ++i)
    {
        Rectangle button = UiLayout_GetCommandButtonRect(i);
        bool hovered = mouse_in_view && CheckCollisionPointRec(mouse, button);
        bool active = false;
        bool disabled = false;
        const char *label = "";
        if (i == 0) { label = "Build [B]"; active = game->build_mode_enabled; }
        if (i == 1) { label = "Train [Q]"; disabled = !can_train_button; }
        if (i == 2) { label = "Tech [T]"; }
        if (i == 3) { label = "House [1]"; active = game->build_mode_enabled && game->selected_build_type == BUILDING_TYPE_HOUSE; disabled = !game->build_mode_enabled; }
        if (i == 4) { label = "Storage [2]"; active = game->build_mode_enabled && game->selected_build_type == BUILDING_TYPE_STORAGE_PIT; disabled = !game->build_mode_enabled; }
        if (i == 5) { label = "Cancel"; disabled = !game->build_mode_enabled; }
        Render_DrawBevelButton(button, label, active, disabled, hovered);
    }
}

static void Render_DrawSceneSwitchButton(const GameState *game)
{
    Rectangle button = UiLayout_GetSceneSwitchButton();
    Vector2 raw_mouse = GetMousePosition();
    bool hovered = UiScale_IsInViewport(raw_mouse) &&
                   CheckCollisionPointRec(UiScale_ScreenToVirtual(raw_mouse), button);
    Render_DrawBevelButton(
        button,
        (game->active_scene == SCENE_MATCH) ? "Tech Tree [T]" : "Back To Match [T]",
        false,
        false,
        hovered
    );
}

static void Render_DrawTechScene(const GameState *game)
{
    const int screen_width = UiScale_GetVirtualWidth();
    const int screen_height = UiScale_GetVirtualHeight();
    UiWindowLayout window = UiLayout_GetWindowLayout((float)screen_width - 120.0f, (float)screen_height - 420.0f, 64.0f, 56.0f);
    DrawRectangle(0, 0, screen_width, screen_height, (Color){21, 20, 27, 255});
    DrawRectangle(0, 0, screen_width, HUD_TOP_PANEL_HEIGHT, (Color){18, 24, 30, 230});
    DrawRectangle(
        0,
        screen_height - HUD_BOTTOM_PANEL_HEIGHT,
        screen_width,
        HUD_BOTTOM_PANEL_HEIGHT,
        (Color){16, 21, 27, 235}
    );

    DrawText("Technology Progression", 20, 14, 26, (Color){220, 230, 245, 255});
    DrawText("Placeholder scene foundation (A4.2).", 20, 86, 24, (Color){200, 205, 220, 255});
    DrawText("Use [T] or top button to return to match.", 20, 122, 20, (Color){170, 195, 220, 255});

    Render_DrawBevelPanel(window.frame, (Color){34, 38, 48, 240}, (Color){95, 120, 150, 220}, (Color){18, 22, 30, 230});
    DrawLine((int)window.frame.x + 1, (int)window.header.y + (int)window.header.height, (int)(window.frame.x + window.frame.width) - 2, (int)window.header.y + (int)window.header.height, (Color){95, 120, 150, 220});
    DrawText("TECH TREE", (int)window.header.x + 20, (int)window.header.y + 18, 24, (Color){210, 220, 235, 255});
    DrawText("Tech tree nodes will be rendered here in A5.", (int)window.body.x + 30, (int)window.body.y + 24, 24, (Color){190, 210, 230, 255});

    DrawText("Economy snapshot", 20, screen_height - HUD_BOTTOM_PANEL_HEIGHT + 16, 20, (Color){210, 220, 235, 255});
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
    DrawText(stockpile_text, 20, screen_height - HUD_BOTTOM_PANEL_HEIGHT + 44, 20, (Color){195, 210, 225, 255});

    Render_DrawSceneSwitchButton(game);
}

static void Render_DrawMenuScene(const GameState *game)
{
    int screen_w = UiScale_GetVirtualWidth();
    int screen_h = UiScale_GetVirtualHeight();
    UiWindowLayout window = UiLayout_GetWindowLayout(760.0f, 360.0f, 94.0f, 70.0f);

    DrawRectangleGradientV(0, 0, screen_w, screen_h, (Color){23, 27, 36, 255}, (Color){16, 20, 28, 255});
    DrawText("RTS Prototype", 28, 24, 46, (Color){228, 234, 244, 255});
    DrawText("Main Menu", 30, 76, 24, (Color){166, 190, 220, 255});

    Rectangle panel = window.frame;
    DrawRectangleRounded(panel, 0.03f, 6, (Color){28, 34, 45, 238});
    DrawRectangleRoundedLinesEx(panel, 0.03f, 6, 2.0f, (Color){86, 118, 154, 230});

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

static void Render_DrawOptionsScene(const GameState *game)
{
    (void)game;
    int screen_w = UiScale_GetVirtualWidth();
    int screen_h = UiScale_GetVirtualHeight();
    UiWindowLayout window = UiLayout_GetWindowLayout((float)screen_w * 0.78f, (float)screen_h * 0.72f, 70.0f, 56.0f);

    DrawRectangle(0, 0, screen_w, screen_h, (Color){18, 20, 24, 255});
    Render_DrawBevelPanel(window.frame, (Color){34, 38, 48, 240}, (Color){95, 120, 150, 220}, (Color){18, 22, 30, 230});
    DrawText("OPTIONS", (int)window.header.x + 20, (int)window.header.y + 20, 28, (Color){214, 226, 240, 255});
    DrawText("Placeholder screen: input, graphics and audio panels go here.", (int)window.body.x + 20, (int)window.body.y + 26, 22, (Color){180, 200, 220, 255});
    DrawText("F10 - back to main menu", (int)window.footer.x + 20, (int)window.footer.y + 16, 20, (Color){160, 184, 210, 255});
}

static void Render_DrawGameOverScene(const GameState *game)
{
    (void)game;
    int screen_w = UiScale_GetVirtualWidth();
    int screen_h = UiScale_GetVirtualHeight();
    UiWindowLayout window = UiLayout_GetWindowLayout((float)screen_w * 0.72f, (float)screen_h * 0.60f, 70.0f, 56.0f);

    DrawRectangle(0, 0, screen_w, screen_h, (Color){22, 12, 12, 255});
    Render_DrawBevelPanel(window.frame, (Color){56, 28, 24, 240}, (Color){170, 114, 98, 220}, (Color){24, 11, 10, 230});
    DrawText("GAME OVER", (int)window.header.x + 20, (int)window.header.y + 20, 32, (Color){245, 212, 186, 255});
    DrawText("Placeholder screen for result summary and rematch actions.", (int)window.body.x + 20, (int)window.body.y + 26, 22, (Color){235, 190, 170, 255});
    DrawText("F10 - back to main menu", (int)window.footer.x + 20, (int)window.footer.y + 16, 20, (Color){230, 170, 150, 255});
}

static void Render_DrawBevelPanel(Rectangle rect, Color fill, Color light, Color dark)
{
    DrawRectangleRec(rect, fill);
    DrawRectangleLinesEx(rect, 2.0f, dark);
    DrawLineEx((Vector2){rect.x, rect.y}, (Vector2){rect.x + rect.width, rect.y}, 2.0f, light);
    DrawLineEx((Vector2){rect.x, rect.y}, (Vector2){rect.x, rect.y + rect.height}, 2.0f, light);
    DrawLineEx((Vector2){rect.x + rect.width, rect.y}, (Vector2){rect.x + rect.width, rect.y + rect.height}, 2.0f, dark);
    DrawLineEx((Vector2){rect.x, rect.y + rect.height}, (Vector2){rect.x + rect.width, rect.y + rect.height}, 2.0f, dark);
}

static void Render_DrawBevelButton(Rectangle rect, const char *label, bool active, bool disabled, bool hovered)
{
    Color fill = (Color){73, 58, 43, 248};
    Color light = (Color){184, 154, 108, 255};
    Color dark = (Color){31, 24, 16, 255};
    Color text = (Color){242, 225, 186, 255};

    if (active)
    {
        fill = (Color){111, 79, 42, 248};
        light = (Color){218, 186, 125, 255};
    }
    if (hovered && !disabled)
    {
        fill.r += 16;
        fill.g += 16;
        fill.b += 16;
    }
    if (disabled)
    {
        fill = (Color){52, 47, 40, 230};
        light = (Color){96, 88, 78, 230};
        dark = (Color){30, 28, 24, 230};
        text = (Color){144, 136, 122, 230};
    }

    Render_DrawBevelPanel(rect, fill, light, dark);

    int font_size = 18;
    int text_w = MeasureText(label, font_size);
    int text_x = (int)(rect.x + (rect.width - text_w) * 0.5f);
    int text_y = (int)(rect.y + (rect.height - font_size) * 0.5f);
    DrawText(label, text_x, text_y, font_size, text);
}

static Color Render_ColorForResourceType(ResourceType type)
{
    switch (type)
    {
        case RESOURCE_TYPE_FOOD: return (Color){72, 155, 74, 255};
        case RESOURCE_TYPE_WOOD: return (Color){112, 84, 50, 255};
        case RESOURCE_TYPE_STONE: return (Color){130, 130, 130, 255};
        case RESOURCE_TYPE_GOLD: return (Color){200, 168, 55, 255};
        case RESOURCE_TYPE_NONE:
        default:
            return (Color){58, 150, 64, 255};
    }
}

static Color Render_ColorForUnitState(const Unit *unit)
{
    if (!unit->active)
        return (Color){80, 80, 80, 255};

    switch (unit->task)
    {
        case UNIT_TASK_TO_RESOURCE: return (Color){70, 200, 90, 255};
        case UNIT_TASK_GATHERING: return (Color){40, 170, 60, 255};
        case UNIT_TASK_TO_DROPOFF: return (Color){200, 180, 70, 255};
        case UNIT_TASK_TO_ATTACK: return (Color){210, 70, 70, 255};
        case UNIT_TASK_TO_BUILD: return (Color){220, 170, 80, 255};
        case UNIT_TASK_BUILDING: return (Color){240, 210, 90, 255};
        case UNIT_TASK_IDLE:
        default: return (Color){150, 150, 150, 255};
    }
}

static void Render_DrawCommandFeedback(const GameState *game)
{
    if (!game->command_feedback.active || game->command_feedback.type == COMMAND_FEEDBACK_NONE)
    {
        return;
    }

    float cx = WORLD_ORIGIN_X + game->command_feedback.tx * TILE_SIZE + TILE_SIZE * 0.5f;
    float cy = WORLD_ORIGIN_Y + game->command_feedback.ty * TILE_SIZE + TILE_SIZE * 0.5f;

    if (game->command_feedback.type == COMMAND_FEEDBACK_ATTACK &&
        game->command_feedback.target_unit_id >= 0 &&
        game->command_feedback.target_unit_id < game->unit_count)
    {
        const Unit *target = &game->units[game->command_feedback.target_unit_id];
        if (target->active)
        {
            cx = target->wx + TILE_SIZE * 0.5f;
            cx += WORLD_ORIGIN_X;
            cy = WORLD_ORIGIN_Y + target->wy + TILE_SIZE * 0.5f;
        }
    }

    Color color = (Color){180, 180, 180, 230};
    switch (game->command_feedback.type)
    {
        case COMMAND_FEEDBACK_MOVE: color = (Color){90, 170, 255, 230}; break;
        case COMMAND_FEEDBACK_GATHER: color = (Color){80, 210, 110, 230}; break;
        case COMMAND_FEEDBACK_ATTACK: color = (Color){230, 80, 80, 230}; break;
        case COMMAND_FEEDBACK_BUILD: color = (Color){240, 200, 90, 230}; break;
        case COMMAND_FEEDBACK_RALLY: color = (Color){120, 210, 255, 230}; break;
        case COMMAND_FEEDBACK_NONE:
        default: break;
    }

    float t = (float)GetTime();
    float pulse = 3.0f + 2.0f * sinf(t * 18.0f);
    float radius = TILE_SIZE * 0.35f + pulse;

    DrawCircleLines((int)cx, (int)cy, radius, color);
    DrawLine((int)(cx - 8), (int)cy, (int)(cx + 8), (int)cy, color);
    DrawLine((int)cx, (int)(cy - 8), (int)cx, (int)(cy + 8), color);
}

static void Render_DrawMinimap(const GameState *game)
{
    const Rectangle minimap = UiLayout_GetMinimapRect();
    const int mini_x = (int)minimap.x;
    const int mini_y = (int)minimap.y;
    const int mini_w = (int)minimap.width;
    const int mini_h = (int)minimap.height;
    const float sx = (float)mini_w / (float)(MAP_WIDTH * TILE_SIZE);
    const float sy = (float)mini_h / (float)(MAP_HEIGHT * TILE_SIZE);

    DrawRectangle(mini_x, mini_y, mini_w, mini_h, (Color){18, 24, 30, 210});
    DrawRectangleLines(mini_x, mini_y, mini_w, mini_h, (Color){140, 150, 160, 220});

    for (int i = 0; i < game->building_count; ++i)
    {
        const Building *b = &game->buildings[i];
        if (!b->active)
            continue;

        Color c = (b->owner_id == 0) ? (Color){170, 130, 90, 255} : (Color){170, 80, 80, 255};
        int x = mini_x + (int)(b->tx * TILE_SIZE * sx);
        int y = mini_y + (int)(b->ty * TILE_SIZE * sy);
        int w = (int)(b->width * TILE_SIZE * sx);
        int h = (int)(b->height * TILE_SIZE * sy);
        if (w < 2) w = 2;
        if (h < 2) h = 2;
        DrawRectangle(x, y, w, h, c);
    }

    for (int i = 0; i < game->resource_count; ++i)
    {
        const ResourceNode *r = &game->resources[i];
        if (!r->active)
            continue;

        int x = mini_x + (int)(r->tx * TILE_SIZE * sx);
        int y = mini_y + (int)(r->ty * TILE_SIZE * sy);
        DrawRectangle(x, y, 2, 2, Render_ColorForResourceType(r->type));
    }

    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *u = &game->units[i];
        if (!u->active)
            continue;

        Color c = (u->owner_id == 0) ? (Color){90, 180, 255, 255} : (Color){230, 95, 95, 255};
        int x = mini_x + (int)(u->wx * sx);
        int y = mini_y + (int)(u->wy * sy);
        DrawRectangle(x, y, 2, 2, c);
    }
}
