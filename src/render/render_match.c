/*
    Match-scene rendering.

    This file draws world space (grid, units, buildings, resources) and
    match HUD elements (info panel, command buttons, minimap).
*/

#include <math.h>
#include <stdio.h>
#include "raylib.h"
#include "palette.h"
#include "render_assets.h"
#include "render_internal.h"
#include "../game/constants.h"
#include "../game/ui_blocks.h"
#include "../game/ui_containers.h"
#include "../game/ui_layout.h"
#include "../game/ui_scale.h"
#include "../game/world_camera.h"
#include "../game/technology_system.h"
#include "../data/data_runtime.h"
#include "../core/coords.h"
#include "../core/preview_projection.h"

static void RenderTileCoordinates(int tx, int ty, int wx, int wy, int tile_size);
static void Render_DrawSelectionBox(const SelectionBox *selection);
static void Render_DrawWorldEntitiesSorted(const GameState *game);
static void Render_DrawBuildingShape(const GameState *game, int building_index);
static void Render_DrawBuildPreview(const GameState *game);
static void Render_DrawResourceShape(const GameState *game, int resource_index);
static void Render_DrawUnitShape(const GameState *game, int unit_index);
static void Render_DrawHud(const GameState *game);
static Color Render_ColorForResourceType(ResourceType type);
static Color Render_ColorForUnitState(const Unit *unit);
static Color Render_ColorForTerrainType(unsigned char terrain_type);
static void Render_DrawTerrainCell(const GameState *game, int tx, int ty, Color fill, Color line);
static bool Render_IsPlayablePreviewTile(const GameState *game, int tx, int ty);
static void Render_DrawCommandFeedback(const GameState *game);
static void Render_DrawMinimap(const GameState *game);
static Rectangle Render_MinimapWorldBounds(const GameState *game, bool iso_minimap);
static MapProjectionMode Render_WorldProjection(const GameState *game);
static Vector2 Render_TileOrigin(const GameState *game, int tx, int ty);
static Vector2 Render_TileCenter(const GameState *game, int tx, int ty);
static RenderSpriteId Render_ResourceSpriteId(ResourceType type);
static RenderSpriteId Render_UnitSpriteId(const Unit *unit);
static RenderSpriteId Render_BuildingSpriteId(const Building *building);
static Vector2 Render_ProjectUnitCenter(const GameState *game, const Unit *u);
static Vector2 Render_WorldToTileForPreview(const GameState *game, Vector2 world);
static Vector2 Render_MarkerCenterForIsoBias(const GameState *game, Vector2 center);
static Vector2 Render_MinimapProjectPoint(
    float world_x,
    float world_y,
    bool isometric,
    float min_u,
    float min_v,
    float scale,
    float pad_x,
    float pad_y
);

static MapProjectionMode g_render_projection_mode = MAP_PROJECTION_ORTHOGRAPHIC;
static Vector2 g_render_projection_offset = {0};
static Vector2 g_render_camera_world = {0};

typedef enum
{
    RENDER_WORLD_ENTITY_BUILDING = 0,
    RENDER_WORLD_ENTITY_RESOURCE,
    RENDER_WORLD_ENTITY_UNIT
} RenderWorldEntityType;

typedef struct
{
    RenderWorldEntityType type;
    int index;
    int depth_key;
} RenderWorldEntity;

static MapProjectionMode Render_WorldProjection(const GameState *game)
{
    if (game && game->render_preview_isometric)
    {
        return MAP_PROJECTION_ISOMETRIC_DIAMOND;
    }
    return MAP_PROJECTION_ORTHOGRAPHIC;
}

static Vector2 Render_TileOrigin(const GameState *game, int tx, int ty)
{
    Vector2 pos = Map_TileToWorldProjected(tx, ty, Render_WorldProjection(game));
    pos.x += g_render_projection_offset.x;
    pos.y += g_render_projection_offset.y;
    pos.x -= g_render_camera_world.x;
    pos.y -= g_render_camera_world.y;
    return pos;
}

static Vector2 Render_TileCenter(const GameState *game, int tx, int ty)
{
    Vector2 pos = Render_TileOrigin(game, tx, ty);
    if (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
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

static RenderSpriteId Render_ResourceSpriteId(ResourceType type)
{
    switch (type)
    {
        case RESOURCE_TYPE_FOOD:
            return RENDER_SPRITE_RESOURCE_FOOD;
        case RESOURCE_TYPE_WOOD:
            return RENDER_SPRITE_RESOURCE_WOOD;
        case RESOURCE_TYPE_STONE:
            return RENDER_SPRITE_RESOURCE_STONE;
        case RESOURCE_TYPE_GOLD:
            return RENDER_SPRITE_RESOURCE_GOLD;
        case RESOURCE_TYPE_NONE:
        default:
            return RENDER_SPRITE_RESOURCE_FOOD;
    }
}

static RenderSpriteId Render_UnitSpriteId(const Unit *unit)
{
    (void)unit;
    return RENDER_SPRITE_UNIT_VILLAGER;
}

static RenderSpriteId Render_BuildingSpriteId(const Building *building)
{
    if (!building)
    {
        return RENDER_SPRITE_NONE;
    }

    switch (building->type)
    {
        case BUILDING_TYPE_TOWN_CENTER:
            return RENDER_SPRITE_BUILDING_TOWN_CENTER;
        case BUILDING_TYPE_HOUSE:
            return RENDER_SPRITE_BUILDING_HOUSE;
        case BUILDING_TYPE_STORAGE_PIT:
            return RENDER_SPRITE_BUILDING_STORAGE_PIT;
        default:
            return RENDER_SPRITE_BUILDING_HOUSE;
    }
}

static Vector2 Render_ProjectUnitCenter(const GameState *game, const Unit *u)
{
    Vector2 p = {0};
    if (!u)
    {
        return p;
    }

    if (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        float gx = (u->wx + TILE_SIZE * 0.5f) / (float)TILE_SIZE;
        float gy = (u->wy + TILE_SIZE * 0.5f) / (float)TILE_SIZE;
        p.x = (float)WORLD_ORIGIN_X + g_render_projection_offset.x + (gx - gy) * (float)TILE_SIZE - g_render_camera_world.x;
        p.y = (float)WORLD_ORIGIN_Y + g_render_projection_offset.y + (gx + gy) * (TILE_SIZE * 0.5f) - g_render_camera_world.y;
        return p;
    }

    p.x = WORLD_ORIGIN_X + u->wx + TILE_SIZE * 0.5f - g_render_camera_world.x;
    p.y = WORLD_ORIGIN_Y + u->wy + TILE_SIZE * 0.5f - g_render_camera_world.y;
    return p;
}

static Vector2 Render_WorldToTileForPreview(const GameState *game, Vector2 world)
{
    world.x += g_render_camera_world.x;
    world.y += g_render_camera_world.y;
    if (g_render_projection_mode == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        world.x -= g_render_projection_offset.x;
        world.y -= g_render_projection_offset.y;
    }
    return Map_WorldToTileProjected(world.x, world.y, Render_WorldProjection(game));
}

static Vector2 Render_MarkerCenterForIsoBias(const GameState *game, Vector2 center)
{
    if (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        center.y -= TILE_SIZE * 0.20f;
    }
    return center;
}

void Render_DrawMatchScene(GameState *game)
{
    bool render_debug_show_coordinates = false;
    int map_pixel_width = MAP_WIDTH * TILE_SIZE;
    int map_pixel_height = MAP_HEIGHT * TILE_SIZE;
    int screen_width = UiScale_GetVirtualWidth();
    int screen_height = UiScale_GetVirtualHeight();
    g_render_projection_mode = Render_WorldProjection(game);
    g_render_projection_offset = (g_render_projection_mode == MAP_PROJECTION_ISOMETRIC_DIAMOND)
        ? PreviewProjection_GetIsoOffset(&game->map)
        : (Vector2){0};
    g_render_camera_world = game ? (Vector2){game->world_camera.world_x, game->world_camera.world_y} : (Vector2){0};

    DrawRectangle(
        (int)((float)WORLD_ORIGIN_X - g_render_camera_world.x),
        (int)((float)WORLD_ORIGIN_Y - g_render_camera_world.y),
        map_pixel_width,
        map_pixel_height,
        (Color){44, 39, 35, 255}
    );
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

    for (int y = 0; y < MAP_HEIGHT; y++)
    {
        for (int x = 0; x < MAP_WIDTH; x++)
        {
            if (g_render_projection_mode == MAP_PROJECTION_ISOMETRIC_DIAMOND &&
                !Render_IsPlayablePreviewTile(game, x, y))
            {
                continue;
            }

            Vector2 tile_pos = Render_TileOrigin(game, x, y);
            int world_x = (int)tile_pos.x;
            int world_y = (int)tile_pos.y;

            unsigned char terrain = game->map.terrain_type[y][x];
            Render_DrawTerrainCell(game, x, y, Render_ColorForTerrainType(terrain), PALETTE_GRID);
            if (render_debug_show_coordinates)
            {
                RenderTileCoordinates(x, y, world_x, world_y, TILE_SIZE);
            }
        }
    }

    Render_DrawWorldEntitiesSorted(game);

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
    {
        font_size = 8;
    }

    int text_width = MeasureText(buffer, font_size);
    int text_x = wx + (tile_size - text_width) / 2;
    int text_y = wy + (tile_size - font_size) / 2;

    DrawText(buffer, text_x, text_y, font_size, PALETTE_COORD_TEXT);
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

static Color Render_ColorForTerrainType(unsigned char terrain_type)
{
    if (terrain_type == MAP_TERRAIN_DIRT)
    {
        return (Color){96, 80, 56, 255};
    }
    if (terrain_type == MAP_TERRAIN_WATER)
    {
        return (Color){48, 88, 132, 255};
    }
    if (terrain_type == MAP_TERRAIN_CLIFF)
    {
        return (Color){94, 94, 106, 255};
    }
    return (Color){70, 88, 70, 255};
}

static void Render_DrawTerrainCell(const GameState *game, int tx, int ty, Color fill, Color line)
{
    Vector2 tile_pos = Render_TileOrigin(game, tx, ty);
    if (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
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

static bool Render_IsPlayablePreviewTile(const GameState *game, int tx, int ty)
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

static Rectangle Render_MinimapWorldBounds(const GameState *game, bool iso_minimap)
{
    Rectangle bounds = {
        (float)WORLD_ORIGIN_X,
        (float)WORLD_ORIGIN_Y,
        (float)(MAP_WIDTH * TILE_SIZE),
        (float)(MAP_HEIGHT * TILE_SIZE)
    };
    if (!game || !iso_minimap)
    {
        return bounds;
    }

    int min_tx = MAP_WIDTH;
    int min_ty = MAP_HEIGHT;
    int max_tx = -1;
    int max_ty = -1;
    for (int ty = 0; ty < MAP_HEIGHT; ++ty)
    {
        for (int tx = 0; tx < MAP_WIDTH; ++tx)
        {
            if (!Render_IsPlayablePreviewTile(game, tx, ty))
            {
                continue;
            }
            if (tx < min_tx) min_tx = tx;
            if (ty < min_ty) min_ty = ty;
            if (tx > max_tx) max_tx = tx;
            if (ty > max_ty) max_ty = ty;
        }
    }

    if (max_tx < min_tx || max_ty < min_ty)
    {
        return bounds;
    }

    bounds.x = (float)WORLD_ORIGIN_X + min_tx * TILE_SIZE;
    bounds.y = (float)WORLD_ORIGIN_Y + min_ty * TILE_SIZE;
    bounds.width = (float)((max_tx - min_tx + 1) * TILE_SIZE);
    bounds.height = (float)((max_ty - min_ty + 1) * TILE_SIZE);
    return bounds;
}

static void Render_DrawWorldEntitiesSorted(const GameState *game)
{
    RenderWorldEntity entities[MAX_BUILDINGS + MAX_RESOURCES + MAX_UNITS];
    int entity_count = 0;
    const MapProjectionMode projection = Render_WorldProjection(game);

    for (int i = 0; i < game->building_count; ++i)
    {
        const Building *building = &game->buildings[i];
        if (!building->active)
        {
            continue;
        }
        if (entity_count >= (int)(sizeof(entities) / sizeof(entities[0])))
        {
            break;
        }
        entities[entity_count++] = (RenderWorldEntity){
            .type = RENDER_WORLD_ENTITY_BUILDING,
            .index = i,
            .depth_key = Map_TileDepthKeyProjected(building->tx, building->ty, projection)
        };
    }

    for (int i = 0; i < game->resource_count; ++i)
    {
        const ResourceNode *resource = &game->resources[i];
        if (!resource->active)
        {
            continue;
        }
        if (entity_count >= (int)(sizeof(entities) / sizeof(entities[0])))
        {
            break;
        }
        entities[entity_count++] = (RenderWorldEntity){
            .type = RENDER_WORLD_ENTITY_RESOURCE,
            .index = i,
            .depth_key = Map_TileDepthKeyProjected(resource->tx, resource->ty, projection)
        };
    }

    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (!unit->active)
        {
            continue;
        }

        Vector2 tile = Map_WorldToTileProjected(
            (float)WORLD_ORIGIN_X + unit->wx + TILE_SIZE * 0.5f,
            (float)WORLD_ORIGIN_Y + unit->wy + TILE_SIZE * 0.5f,
            projection
        );
        if (entity_count >= (int)(sizeof(entities) / sizeof(entities[0])))
        {
            break;
        }
        entities[entity_count++] = (RenderWorldEntity){
            .type = RENDER_WORLD_ENTITY_UNIT,
            .index = i,
            .depth_key = Map_TileDepthKeyProjected((int)tile.x, (int)tile.y, projection)
        };
    }

    for (int i = 1; i < entity_count; ++i)
    {
        RenderWorldEntity key = entities[i];
        int j = i - 1;
        while (j >= 0)
        {
            bool depth_after = entities[j].depth_key > key.depth_key;
            bool same_depth_type_after = entities[j].depth_key == key.depth_key &&
                                         entities[j].type > key.type;
            bool same_depth_type_index_after = entities[j].depth_key == key.depth_key &&
                                               entities[j].type == key.type &&
                                               entities[j].index > key.index;
            if (!depth_after && !same_depth_type_after && !same_depth_type_index_after)
            {
                break;
            }
            entities[j + 1] = entities[j];
            --j;
        }
        entities[j + 1] = key;
    }

    for (int i = 0; i < entity_count; ++i)
    {
        switch (entities[i].type)
        {
            case RENDER_WORLD_ENTITY_BUILDING:
                Render_DrawBuildingShape(game, entities[i].index);
                break;
            case RENDER_WORLD_ENTITY_RESOURCE:
                Render_DrawResourceShape(game, entities[i].index);
                break;
            case RENDER_WORLD_ENTITY_UNIT:
                Render_DrawUnitShape(game, entities[i].index);
                break;
            default:
                break;
        }
    }
}

static void Render_DrawBuildingShape(const GameState *game, int building_index)
{
    if (building_index < 0 || building_index >= game->building_count)
    {
        return;
    }

    {
        const Building *building = &game->buildings[building_index];
        if (!building->active)
        {
            return;
        }

        Vector2 tile_pos = Render_TileOrigin(game, building->tx, building->ty);
        int world_x = (int)tile_pos.x;
        int world_y = (int)tile_pos.y;
        int width = building->width * TILE_SIZE;
        int height = building->height * TILE_SIZE;
        Color fill = (building->owner_id == 0) ? (Color){150, 105, 65, 255} : (Color){145, 80, 80, 255};
        Color border = (building->owner_id == 0) ? (Color){95, 65, 38, 255} : (Color){95, 40, 40, 255};

        if (building->under_construction)
        {
            fill.a = 140;
            border = (Color){220, 180, 70, 255};
        }

        if (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
        {
            float half_w = (float)TILE_SIZE;
            float half_h = TILE_SIZE * 0.5f;
            for (int oy = 0; oy < building->height; ++oy)
            {
                for (int ox = 0; ox < building->width; ++ox)
                {
                    int tx = building->tx + ox;
                    int ty = building->ty + oy;
                    Vector2 o = Render_TileOrigin(game, tx, ty);
                    Vector2 top = o;
                    Vector2 right = (Vector2){o.x + half_w, o.y + half_h};
                    Vector2 bottom = (Vector2){o.x, o.y + half_h * 2.0f};
                    Vector2 left = (Vector2){o.x - half_w, o.y + half_h};
                    DrawTriangle(top, right, left, fill);
                    DrawTriangle(bottom, right, left, fill);
                    DrawLineV(top, right, border);
                    DrawLineV(right, bottom, border);
                    DrawLineV(bottom, left, border);
                    DrawLineV(left, top, border);
                    if (game->selected_building_id == building_index)
                    {
                        DrawLineEx(top, right, 2.0f, (Color){120, 210, 255, 255});
                        DrawLineEx(right, bottom, 2.0f, (Color){120, 210, 255, 255});
                        DrawLineEx(bottom, left, 2.0f, (Color){120, 210, 255, 255});
                        DrawLineEx(left, top, 2.0f, (Color){120, 210, 255, 255});
                    }
                }
            }

            Vector2 front_tile = Render_TileCenter(game, building->tx, building->ty);
            Vector2 back_tile = Render_TileCenter(
                game,
                building->tx + building->width - 1,
                building->ty + building->height - 1
            );
            Vector2 center = {
                (front_tile.x + back_tile.x) * 0.5f,
                (front_tile.y + back_tile.y) * 0.5f
            };
            float body_w = TILE_SIZE * (0.60f + building->width * 0.45f);
            float body_h = TILE_SIZE * (0.55f + building->height * 0.35f);
            Rectangle body_rect = {
                center.x - body_w * 0.5f,
                center.y - body_h,
                body_w,
                body_h
            };
            RenderAssets_DrawSpritePlaceholderRect(
                Render_BuildingSpriteId(building),
                body_rect,
                fill,
                border
            );

            const char *label = "";
            if (building->type == BUILDING_TYPE_TOWN_CENTER)
            {
                label = "TC";
            }
            if (building->type == BUILDING_TYPE_HOUSE)
            {
                label = "H";
            }
            if (building->type == BUILDING_TYPE_STORAGE_PIT)
            {
                label = "SP";
            }
            int label_size = 12;
            int label_w = MeasureText(label, label_size);
            DrawRectangle((int)body_rect.x + 2, (int)body_rect.y + 2, label_w + 6, label_size + 2, (Color){24, 20, 16, 200});
            DrawText(label, (int)body_rect.x + 5, (int)body_rect.y + 3, label_size, (Color){241, 221, 183, 255});

            if (building->under_construction && building->build_time_seconds > 0.0f)
            {
                float ratio = building->build_progress_seconds / building->build_time_seconds;
                if (ratio < 0.0f)
                {
                    ratio = 0.0f;
                }
                if (ratio > 1.0f)
                {
                    ratio = 1.0f;
                }
                int bar_w = (int)body_rect.width - 8;
                int bar_x = (int)body_rect.x + 4;
                int bar_y = (int)(body_rect.y + body_rect.height * 0.55f);
                DrawRectangle(bar_x, bar_y, bar_w, 4, (Color){60, 45, 35, 200});
                DrawRectangle(bar_x, bar_y, (int)(bar_w * ratio), 4, (Color){230, 200, 90, 235});
            }

            if (building->has_rally_point && !building->under_construction)
            {
                int sx = (int)center.x;
                int sy = (int)(center.y - TILE_SIZE * 0.25f);
                Vector2 rally_pos = Render_TileCenter(game, building->rally_tx, building->rally_ty);
                Vector2 rally_marker = Render_MarkerCenterForIsoBias(game, rally_pos);
                int rx = (int)rally_marker.x;
                int ry = (int)rally_marker.y;
                DrawLine(sx, sy, rx, ry, (Color){120, 210, 255, 180});
                DrawCircleLines(rx, ry, 6.0f, (Color){120, 210, 255, 220});
            }
            return;
        }

        RenderAssets_DrawSpritePlaceholderRect(
            Render_BuildingSpriteId(building),
            (Rectangle){(float)world_x, (float)world_y, (float)width, (float)height},
            fill,
            border
        );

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
            DrawCircle(
                world_x + width / 2,
                world_y + height / 2,
                (float)(width < height ? width : height) * 0.28f,
                (Color){92, 74, 52, building->under_construction ? 140 : 255}
            );
            DrawCircleLines(
                world_x + width / 2,
                world_y + height / 2,
                (float)(width < height ? width : height) * 0.28f,
                (Color){58, 44, 30, 255}
            );
            DrawLine(world_x + 7, world_y + 7, world_x + width - 7, world_y + height - 7, (Color){130, 104, 72, 220});
        }

        const char *label = "";
        if (building->type == BUILDING_TYPE_TOWN_CENTER)
        {
            label = "TC";
        }
        if (building->type == BUILDING_TYPE_HOUSE)
        {
            label = "H";
        }
        if (building->type == BUILDING_TYPE_STORAGE_PIT)
        {
            label = "SP";
        }
        int label_size = 12;
        int label_w = MeasureText(label, label_size);
        DrawRectangle(world_x + 2, world_y + 2, label_w + 6, label_size + 2, (Color){24, 20, 16, 200});
        DrawText(label, world_x + 5, world_y + 3, label_size, (Color){241, 221, 183, 255});

        if (game->selected_building_id == building_index)
        {
            DrawRectangleLinesEx(
                (Rectangle){(float)world_x - 2, (float)world_y - 2, (float)width + 4, (float)height + 4},
                2.0f,
                (Color){120, 210, 255, 255}
            );
        }

        if (building->under_construction && building->build_time_seconds > 0.0f)
        {
            float ratio = building->build_progress_seconds / building->build_time_seconds;
            if (ratio < 0.0f)
            {
                ratio = 0.0f;
            }
            if (ratio > 1.0f)
            {
                ratio = 1.0f;
            }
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
            Vector2 rally_pos = Render_TileCenter(game, building->rally_tx, building->rally_ty);
            int rx = (int)rally_pos.x;
            int ry = (int)rally_pos.y;
            DrawLine(sx, sy, rx, ry, (Color){120, 210, 255, 180});
            DrawCircleLines(rx, ry, 6.0f, (Color){120, 210, 255, 220});
        }
    }
}

static void Render_DrawResourceShape(const GameState *game, int resource_index)
{
    if (resource_index < 0 || resource_index >= game->resource_count)
    {
        return;
    }

    {
        const ResourceNode *resource = &game->resources[resource_index];
        if (!resource->active)
        {
            return;
        }

        Vector2 tile_pos = Render_TileOrigin(game, resource->tx, resource->ty);
        Vector2 center = Render_TileCenter(game, resource->tx, resource->ty);
        int world_x = (int)tile_pos.x;
        int world_y = (int)tile_pos.y;
        Rectangle rect = {0};
        if (g_render_projection_mode == MAP_PROJECTION_ISOMETRIC_DIAMOND)
        {
            rect = (Rectangle){
                center.x - TILE_SIZE * 0.35f,
                center.y - TILE_SIZE * 0.55f,
                TILE_SIZE * 0.70f,
                TILE_SIZE * 0.70f
            };
        }
        else
        {
            rect = (Rectangle){
                (float)world_x + 4.0f,
                (float)world_y + 4.0f,
                (float)TILE_SIZE - 8.0f,
                (float)TILE_SIZE - 8.0f
            };
        }
        Color fill = Render_ColorForResourceType(resource->type);
        Color border = (Color){24, 28, 24, 180};
        RenderAssets_DrawSpritePlaceholderRect(
            Render_ResourceSpriteId(resource->type),
            rect,
            fill,
            border
        );

        char amount_text[20];
        snprintf(
            amount_text,
            sizeof(amount_text),
            "%s:%d",
            Resource_TypeShortName(resource->type),
            resource->amount
        );
        int text_w = MeasureText(amount_text, 10);
        int text_x = (int)center.x - text_w / 2;
        int text_y = (int)(rect.y + rect.height + 2.0f);
        DrawText(amount_text, text_x, text_y, 10, (Color){220, 255, 220, 255});
    }
}

static void Render_DrawUnitShape(const GameState *game, int unit_index)
{
    if (unit_index < 0 || unit_index >= game->unit_count)
    {
        return;
    }

    const Unit *u = &game->units[unit_index];
    if (!u->active)
    {
        return;
    }

    Color base_color = (u->owner_id == 0) ? PALETTE_UNIT : (Color){195, 70, 70, 255};
    Color unit_color = (u->selected && u->owner_id == 0) ? (Color){255, 210, 90, 255} : base_color;

    {
        Vector2 projected = Render_ProjectUnitCenter(game, u);
        float cx = projected.x;
        float cy = projected.y;
        float box_w = (float)(2 * (TILE_SIZE / 3));
        float box_h = (float)(2 * (TILE_SIZE / 3));
        float box_x = cx - (TILE_SIZE / 3);
        float box_y = cy - (TILE_SIZE / 3);
        if (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
        {
            box_w = TILE_SIZE * 0.50f;
            box_h = TILE_SIZE * 0.72f;
            box_x = cx - box_w * 0.5f;
            box_y = cy - box_h;
        }
        Rectangle unit_rect = {
            box_x,
            box_y,
            box_w,
            box_h
        };
        RenderAssets_DrawSpritePlaceholderRect(
            Render_UnitSpriteId(u),
            unit_rect,
            unit_color,
            (Color){28, 24, 24, 180}
        );
    }

    if (u->selected && u->owner_id == 0)
    {
        Vector2 projected = Render_ProjectUnitCenter(game, u);
        projected = Render_MarkerCenterForIsoBias(game, projected);
        float ring_radius = TILE_SIZE / 3 + 3;
        if (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
        {
            ring_radius = TILE_SIZE * 0.30f;
        }
        DrawCircleLines(
            projected.x,
            projected.y,
            ring_radius,
            (Color){255, 245, 180, 255}
        );
    }

    Vector2 projected = Render_ProjectUnitCenter(game, u);
    int hp_bar_width = TILE_SIZE - 8;
    int hp_x = (int)(projected.x - hp_bar_width * 0.5f);
    int hp_y = (int)(projected.y - (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND ? TILE_SIZE * 0.9f : TILE_SIZE * 0.7f));
    float hp_ratio = (u->max_health > 0) ? ((float)u->health / (float)u->max_health) : 0.0f;
    if (hp_ratio < 0.0f)
    {
        hp_ratio = 0.0f;
    }
    if (hp_ratio > 1.0f)
    {
        hp_ratio = 1.0f;
    }
    DrawRectangle(hp_x, hp_y, hp_bar_width, 4, (Color){55, 25, 25, 220});
    DrawRectangle(hp_x, hp_y, (int)(hp_bar_width * hp_ratio), 4, (Color){75, 220, 90, 220});
    projected = Render_MarkerCenterForIsoBias(game, projected);
    DrawCircle(
        projected.x + (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND ? TILE_SIZE * 0.22f : TILE_SIZE / 4),
        projected.y - (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND ? TILE_SIZE * 0.45f : TILE_SIZE / 4),
        3,
        Render_ColorForUnitState(u)
    );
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
    Vector2 tile = Render_WorldToTileForPreview(game, mouse);
    int tx = (int)tile.x;
    int ty = (int)tile.y;
    if (!Map_IsInside(&game->map, tx, ty))
    {
        return;
    }
    bool valid = GameState_CanPlaceBuilding(game, tx, ty, blueprint->width, blueprint->height) &&
                 GameState_CanAfford(game, 0, &blueprint->cost) &&
                 TechnologySystem_IsBuildingUnlocked(game, 0, blueprint->type, NULL);
    Color fill = valid ? (Color){40, 210, 110, 75} : (Color){220, 60, 60, 75};
    Color border = valid ? (Color){55, 230, 130, 220} : (Color){230, 75, 75, 220};

    if (Render_WorldProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        float half_w = (float)TILE_SIZE;
        float half_h = TILE_SIZE * 0.5f;
        for (int oy = 0; oy < blueprint->height; ++oy)
        {
            for (int ox = 0; ox < blueprint->width; ++ox)
            {
                int px = tx + ox;
                int py = ty + oy;
                if (!Map_IsInside(&game->map, px, py))
                {
                    continue;
                }
                Vector2 o = Render_TileOrigin(game, px, py);
                Vector2 top = o;
                Vector2 right = (Vector2){o.x + half_w, o.y + half_h};
                Vector2 bottom = (Vector2){o.x, o.y + half_h * 2.0f};
                Vector2 left = (Vector2){o.x - half_w, o.y + half_h};
                DrawTriangle(top, right, left, fill);
                DrawTriangle(bottom, right, left, fill);
                DrawLineV(top, right, border);
                DrawLineV(right, bottom, border);
                DrawLineV(bottom, left, border);
                DrawLineV(left, top, border);
            }
        }
        return;
    }

    Vector2 tile_pos = Render_TileOrigin(game, tx, ty);
    int world_x = (int)tile_pos.x;
    int world_y = (int)tile_pos.y;
    int width = blueprint->width * TILE_SIZE;
    int height = blueprint->height * TILE_SIZE;
    DrawRectangle(world_x, world_y, width, height, fill);
    DrawRectangleLinesEx((Rectangle){(float)world_x, (float)world_y, (float)width, (float)height}, 2.0f, border);
}

static void Render_DrawHud(const GameState *game)
{
    const int screen_width = UiScale_GetVirtualWidth();
    const int top_y = 10;
    const int bottom_y = UiLayout_GetBottomPanelY();
    const Rectangle minimap = UiLayout_GetMinimapRect();
    const Rectangle info_panel = UiLayout_GetInfoPanelRect();
    const Rectangle actions_panel = UiLayout_GetCommandPanelRect();
    const Vector2 raw_mouse = GetMousePosition();
    const Vector2 mouse = UiScale_ScreenToVirtual(raw_mouse);
    const bool mouse_in_view = UiScale_IsInViewport(raw_mouse);

    bool has_selected_builder = false;
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (unit->active && unit->owner_id == 0 && unit->selected)
        {
            has_selected_builder = true;
            break;
        }
    }

    char stockpile_text[128];
    snprintf(
        stockpile_text,
        sizeof(stockpile_text),
        "P0 Age:%d F:%d W:%d S:%d G:%d Pop:%d/%d",
        (int)game->players[0].age,
        game->players[0].stockpile.food,
        game->players[0].stockpile.wood,
        game->players[0].stockpile.stone,
        game->players[0].stockpile.gold,
        game->players[0].population_used,
        game->players[0].population_cap
    );
    Rectangle top_strip = (Rectangle){10.0f, 8.0f, (float)screen_width - 20.0f, 38.0f};
    Rectangle top_remain = top_strip;
    Rectangle enemy_panel = UiContainer_TakeRight(&top_remain, 220.0f, 10.0f);
    Rectangle preview_panel = UiContainer_TakeRight(&top_remain, 260.0f, 10.0f);
    Rectangle stockpile_panel = top_remain;
    UiBlocks_DrawPanel(stockpile_panel, (Color){49, 37, 24, 240}, (Color){167, 138, 94, 255}, (Color){24, 18, 12, 255});
    DrawText(stockpile_text, (int)stockpile_panel.x + 10, top_y + 4, 22, (Color){242, 225, 186, 255});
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
    UiBlocks_DrawPanel(preview_panel, (Color){49, 37, 24, 240}, (Color){167, 138, 94, 255}, (Color){24, 18, 12, 255});
    DrawText(
        game->render_preview_isometric ? "View: Isometric [F8]" : "View: Normal [F8]",
        (int)preview_panel.x + 10,
        top_y + 10,
        18,
        (Color){220, 220, 210, 255}
    );
    UiBlocks_DrawPanel(enemy_panel, (Color){49, 37, 24, 240}, (Color){167, 138, 94, 255}, (Color){24, 18, 12, 255});
    DrawText(ai_text, (int)enemy_panel.x + 10, top_y + 10, 18, (Color){235, 190, 170, 255});

    UiBlocks_DrawPanel(minimap, (Color){37, 31, 25, 255}, (Color){137, 112, 82, 255}, (Color){18, 14, 10, 255});
    UiBlocks_DrawPanel(info_panel, (Color){37, 31, 25, 255}, (Color){137, 112, 82, 255}, (Color){18, 14, 10, 255});
    UiBlocks_DrawPanel(actions_panel, (Color){37, 31, 25, 255}, (Color){137, 112, 82, 255}, (Color){18, 14, 10, 255});

    const int mini_x = (int)minimap.x;
    const int mini_y = (int)minimap.y;
    const int info_x = (int)info_panel.x + 10;
    const int info_w = (int)info_panel.width - 20;
    int y = (int)info_panel.y + 10;

    if (game->build_mode_enabled)
    {
        const BuildingBlueprint *bp = Building_GetBlueprint(game->selected_build_type);
        if (bp)
        {
            char build_text[220];
            snprintf(
                build_text,
                sizeof(build_text),
                "Build Placement: Type:%d [1/2] Cost F:%d W:%d S:%d G:%d Time:%.1fs",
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
            const char *unlock_reason = "Unlocked";
            bool unlocked = TechnologySystem_IsBuildingUnlocked(game, 0, bp->type, &unlock_reason);
            char age_req_text[128];
            snprintf(
                age_req_text,
                sizeof(age_req_text),
                "Unlock: %s",
                unlocked ? "Unlocked" : unlock_reason
            );
            DrawText(age_req_text, info_x, y, 14, unlocked ? (Color){170, 235, 170, 235} : (Color){255, 170, 140, 235});
            y += 18;
            DrawText("RMB in placement: cancel own construction site", info_x, y, 14, (Color){255, 210, 150, 230});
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
                case RESOURCE_TYPE_FOOD:
                    selected_food += unit->carry_amount;
                    break;
                case RESOURCE_TYPE_WOOD:
                    selected_wood += unit->carry_amount;
                    break;
                case RESOURCE_TYPE_STONE:
                    selected_stone += unit->carry_amount;
                    break;
                case RESOURCE_TYPE_GOLD:
                    selected_gold += unit->carry_amount;
                    break;
                case RESOURCE_TYPE_NONE:
                default:
                    break;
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
                if (ratio < 0.0f)
                {
                    ratio = 0.0f;
                }
                if (ratio > 1.0f)
                {
                    ratio = 1.0f;
                }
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
                {
                    reason = "Disabled: Unit cap reached";
                }
                else if (b->training_queue_count >= BUILDING_TRAIN_QUEUE_MAX)
                {
                    reason = "Disabled: Queue full";
                }
                else if (!GameState_CanSpawnUnitForPlayer(game, b->owner_id, population_cost))
                {
                    reason = "Disabled: Pop cap reached";
                }
                else if (!GameState_CanAfford(game, b->owner_id, &cost))
                {
                    reason = "Disabled: Not enough resources";
                }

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
                const PlayerState *player = &game->players[b->owner_id];
                ResourceStockpile age_cost = (ResourceStockpile){0};
                const char *age_reason = "Ready";
                bool can_age_up = TechnologySystem_QueryAgeUp(game, b->owner_id, &age_cost, &age_reason);
                char age_text[160];
                if (player->age_up_in_progress && player->age_up_total_seconds > 0.0f)
                {
                    float age_ratio = player->age_up_progress_seconds / player->age_up_total_seconds;
                    if (age_ratio < 0.0f)
                    {
                        age_ratio = 0.0f;
                    }
                    if (age_ratio > 1.0f)
                    {
                        age_ratio = 1.0f;
                    }
                    snprintf(age_text, sizeof(age_text), "R Age Up: %.0f%%", age_ratio * 100.0f);
                }
                else if (player->age >= PLAYER_AGE_4)
                {
                    snprintf(age_text, sizeof(age_text), "R Age Up: Max Age");
                }
                else
                {
                    snprintf(
                        age_text,
                        sizeof(age_text),
                        "R Age Up (F:%d W:%d S:%d G:%d): %s",
                        age_cost.food,
                        age_cost.wood,
                        age_cost.stone,
                        age_cost.gold,
                        can_age_up ? "Ready" : age_reason
                    );
                }
                DrawText(age_text, info_x, y, 14, can_age_up || player->age_up_in_progress ? (Color){160, 220, 255, 240} : (Color){255, 170, 140, 255});
                y += 20;
                ResourceStockpile research_cost = (ResourceStockpile){0};
                const char *research_reason = "Ready";
                bool can_research = TechnologySystem_QueryResearch(
                    game,
                    b->owner_id,
                    TECHNOLOGY_LOGISTICS,
                    &research_cost,
                    &research_reason
                );
                char research_text[180];
                if (player->research_in_progress && player->active_research == TECHNOLOGY_LOGISTICS && player->research_total_seconds > 0.0f)
                {
                    float research_ratio = player->research_progress_seconds / player->research_total_seconds;
                    if (research_ratio < 0.0f)
                    {
                        research_ratio = 0.0f;
                    }
                    if (research_ratio > 1.0f)
                    {
                        research_ratio = 1.0f;
                    }
                    snprintf(research_text, sizeof(research_text), "Y Logistics: %.0f%%", research_ratio * 100.0f);
                }
                else if (player->researched[TECHNOLOGY_LOGISTICS])
                {
                    const DataCatalog *catalog = DataRuntime_GetCatalog();
                    int bonus = (catalog && catalog->has_technology[TECHNOLOGY_LOGISTICS])
                        ? catalog->technologies[TECHNOLOGY_LOGISTICS].pop_cap_bonus
                        : RESEARCH_LOGISTICS_POP_CAP_BONUS;
                    snprintf(research_text, sizeof(research_text), "Y Logistics: Researched (+%d pop cap)", bonus);
                }
                else
                {
                    snprintf(
                        research_text,
                        sizeof(research_text),
                        "Y Logistics (F:%d W:%d): %s",
                        research_cost.food,
                        research_cost.wood,
                        can_research ? "Ready" : research_reason
                    );
                }
                DrawText(
                    research_text,
                    info_x,
                    y,
                    14,
                    can_research || player->research_in_progress || player->researched[TECHNOLOGY_LOGISTICS]
                        ? (Color){180, 230, 190, 240}
                        : (Color){255, 170, 140, 255}
                );
                y += 20;
                ResourceStockpile cart_cost = (ResourceStockpile){0};
                const char *cart_reason = "Ready";
                bool can_cart = TechnologySystem_QueryResearch(
                    game,
                    b->owner_id,
                    TECHNOLOGY_HAND_CART,
                    &cart_cost,
                    &cart_reason
                );
                char cart_text[180];
                if (player->research_in_progress && player->active_research == TECHNOLOGY_HAND_CART && player->research_total_seconds > 0.0f)
                {
                    float cart_ratio = player->research_progress_seconds / player->research_total_seconds;
                    if (cart_ratio < 0.0f)
                    {
                        cart_ratio = 0.0f;
                    }
                    if (cart_ratio > 1.0f)
                    {
                        cart_ratio = 1.0f;
                    }
                    snprintf(cart_text, sizeof(cart_text), "U Hand Cart: %.0f%%", cart_ratio * 100.0f);
                }
                else if (player->researched[TECHNOLOGY_HAND_CART])
                {
                    const DataCatalog *catalog = DataRuntime_GetCatalog();
                    int bonus = (catalog && catalog->has_technology[TECHNOLOGY_HAND_CART])
                        ? catalog->technologies[TECHNOLOGY_HAND_CART].gather_bonus_all_resources
                        : RESEARCH_HAND_CART_GATHER_BONUS;
                    snprintf(cart_text, sizeof(cart_text), "U Hand Cart: Researched (+%d gather/cycle)", bonus);
                }
                else
                {
                    snprintf(
                        cart_text,
                        sizeof(cart_text),
                        "U Hand Cart (F:%d W:%d S:%d): %s",
                        cart_cost.food,
                        cart_cost.wood,
                        cart_cost.stone,
                        can_cart ? "Ready" : cart_reason
                    );
                }
                DrawText(
                    cart_text,
                    info_x,
                    y,
                    14,
                    can_cart || player->research_in_progress || player->researched[TECHNOLOGY_HAND_CART]
                        ? (Color){180, 230, 190, 240}
                        : (Color){255, 170, 140, 255}
                );
                y += 20;
                ResourceStockpile pack_cost = (ResourceStockpile){0};
                const char *pack_reason = "Ready";
                bool can_pack = TechnologySystem_QueryResearch(
                    game,
                    b->owner_id,
                    TECHNOLOGY_PACK_FRAMES,
                    &pack_cost,
                    &pack_reason
                );
                char pack_text[190];
                if (player->research_in_progress && player->active_research == TECHNOLOGY_PACK_FRAMES && player->research_total_seconds > 0.0f)
                {
                    float pack_ratio = player->research_progress_seconds / player->research_total_seconds;
                    if (pack_ratio < 0.0f)
                    {
                        pack_ratio = 0.0f;
                    }
                    if (pack_ratio > 1.0f)
                    {
                        pack_ratio = 1.0f;
                    }
                    snprintf(pack_text, sizeof(pack_text), "I Pack Frames: %.0f%%", pack_ratio * 100.0f);
                }
                else if (player->researched[TECHNOLOGY_PACK_FRAMES])
                {
                    const DataCatalog *catalog = DataRuntime_GetCatalog();
                    int bonus = (catalog && catalog->has_technology[TECHNOLOGY_PACK_FRAMES])
                        ? catalog->technologies[TECHNOLOGY_PACK_FRAMES].carry_capacity_bonus
                        : RESEARCH_PACK_FRAMES_CARRY_BONUS;
                    snprintf(pack_text, sizeof(pack_text), "I Pack Frames: Researched (+%d carry)", bonus);
                }
                else
                {
                    snprintf(
                        pack_text,
                        sizeof(pack_text),
                        "I Pack Frames (F:%d W:%d S:%d): %s",
                        pack_cost.food,
                        pack_cost.wood,
                        pack_cost.stone,
                        can_pack ? "Ready" : pack_reason
                    );
                }
                DrawText(
                    pack_text,
                    info_x,
                    y,
                    14,
                    can_pack || player->research_in_progress || player->researched[TECHNOLOGY_PACK_FRAMES]
                        ? (Color){180, 230, 190, 240}
                        : (Color){255, 170, 140, 255}
                );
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
    DrawText(carry_text, info_x, (int)(info_panel.y + info_panel.height) - 24, 14, (Color){220, 220, 220, 255});

    if (game->players[0].defeated)
    {
        DrawText("Alert: Player 0 Defeated", (int)stockpile_panel.x + (int)stockpile_panel.width - 250, top_y + 8, 20, (Color){255, 120, 120, 255});
    }
    else if (game->player_count > 1 && game->players[1].defeated)
    {
        DrawText("Alert: Enemy Defeated", (int)stockpile_panel.x + (int)stockpile_panel.width - 220, top_y + 8, 20, (Color){120, 255, 150, 255});
    }

    if (game->debug_show_tuning)
    {
        ResourceType selected = game->debug_tuning_resource_type;
        int gather_rate = 0;
        if (selected > RESOURCE_TYPE_NONE && selected < RESOURCE_TYPE_COUNT)
        {
            gather_rate = game->economy.gather_per_cycle[selected];
        }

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
        const char *title = "";
        const char *hotkey = "";

        if (i == 0)
        {
            title = "Build";
            hotkey = "";
            active = game->build_mode_enabled;
            disabled = !has_selected_builder;
        }
        if (i == 1)
        {
            title = "Train";
            hotkey = "[Q]";
            disabled = !can_train_button;
        }
        if (i == 2)
        {
            title = "Tech";
            hotkey = "[T]";
        }
        if (i == 3)
        {
            title = "House";
            hotkey = "[1]";
            active = game->build_mode_enabled && game->selected_build_type == BUILDING_TYPE_HOUSE;
            disabled = !has_selected_builder;
        }
        if (i == 4)
        {
            title = "Storage";
            hotkey = "[2]";
            active = game->build_mode_enabled && game->selected_build_type == BUILDING_TYPE_STORAGE_PIT;
            disabled = !has_selected_builder;
        }
        if (i == 5)
        {
            title = "Cancel";
            hotkey = "";
            disabled = !game->build_mode_enabled;
        }

        UiBlocks_DrawButton(button, title, hotkey, active, disabled, hovered);
    }
}

static Color Render_ColorForResourceType(ResourceType type)
{
    switch (type)
    {
        case RESOURCE_TYPE_FOOD:
            return (Color){72, 155, 74, 255};
        case RESOURCE_TYPE_WOOD:
            return (Color){112, 84, 50, 255};
        case RESOURCE_TYPE_STONE:
            return (Color){130, 130, 130, 255};
        case RESOURCE_TYPE_GOLD:
            return (Color){200, 168, 55, 255};
        case RESOURCE_TYPE_NONE:
        default:
            return (Color){58, 150, 64, 255};
    }
}

static Color Render_ColorForUnitState(const Unit *unit)
{
    if (!unit->active)
    {
        return (Color){80, 80, 80, 255};
    }

    switch (unit->task)
    {
        case UNIT_TASK_TO_RESOURCE:
            return (Color){70, 200, 90, 255};
        case UNIT_TASK_GATHERING:
            return (Color){40, 170, 60, 255};
        case UNIT_TASK_TO_DROPOFF:
            return (Color){200, 180, 70, 255};
        case UNIT_TASK_TO_ATTACK:
            return (Color){210, 70, 70, 255};
        case UNIT_TASK_TO_BUILD:
            return (Color){220, 170, 80, 255};
        case UNIT_TASK_BUILDING:
            return (Color){240, 210, 90, 255};
        case UNIT_TASK_IDLE:
        default:
            return (Color){150, 150, 150, 255};
    }
}

static void Render_DrawCommandFeedback(const GameState *game)
{
    if (!game->command_feedback.active || game->command_feedback.type == COMMAND_FEEDBACK_NONE)
    {
        return;
    }

    Vector2 feedback_pos = Render_TileCenter(game, game->command_feedback.tx, game->command_feedback.ty);
    Vector2 marker = Render_MarkerCenterForIsoBias(game, feedback_pos);
    float cx = marker.x;
    float cy = marker.y;

    if (game->command_feedback.type == COMMAND_FEEDBACK_ATTACK &&
        game->command_feedback.target_unit_id >= 0 &&
        game->command_feedback.target_unit_id < game->unit_count)
    {
        const Unit *target = &game->units[game->command_feedback.target_unit_id];
        if (target->active)
        {
            Vector2 projected = Render_ProjectUnitCenter(game, target);
            Vector2 projected_marker = Render_MarkerCenterForIsoBias(game, projected);
            cx = projected_marker.x;
            cy = projected_marker.y;
        }
    }

    Color color = (Color){180, 180, 180, 230};
    switch (game->command_feedback.type)
    {
        case COMMAND_FEEDBACK_MOVE:
            color = (Color){90, 170, 255, 230};
            break;
        case COMMAND_FEEDBACK_GATHER:
            color = (Color){80, 210, 110, 230};
            break;
        case COMMAND_FEEDBACK_ATTACK:
            color = (Color){230, 80, 80, 230};
            break;
        case COMMAND_FEEDBACK_BUILD:
            color = (Color){240, 200, 90, 230};
            break;
        case COMMAND_FEEDBACK_RALLY:
            color = (Color){120, 210, 255, 230};
            break;
        case COMMAND_FEEDBACK_NONE:
        default:
            break;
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
    const float mini_x = minimap.x;
    const float mini_y = minimap.y;
    const float mini_w = minimap.width;
    const float mini_h = minimap.height;
    const bool iso_minimap = game->render_preview_isometric;
    const Rectangle map_bounds = Render_MinimapWorldBounds(game, iso_minimap);
    const float map_min_x = map_bounds.x;
    const float map_min_y = map_bounds.y;
    const float map_w_px = map_bounds.width;
    const float map_h_px = map_bounds.height;
    const float map_max_x = map_min_x + map_w_px;
    const float map_max_y = map_min_y + map_h_px;

    float min_u = 0.0f;
    float max_u = map_w_px;
    float min_v = 0.0f;
    float max_v = map_h_px;
    if (iso_minimap)
    {
        const float corners[4][2] = {
            {map_min_x, map_min_y},
            {map_max_x, map_min_y},
            {map_max_x, map_max_y},
            {map_min_x, map_max_y}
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

    float scale_x = mini_w / span_u;
    float scale_y = mini_h / span_v;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;
    float draw_w = span_u * scale;
    float draw_h = span_v * scale;
    float pad_x = mini_x + (mini_w - draw_w) * 0.5f;
    float pad_y = mini_y + (mini_h - draw_h) * 0.5f;

    DrawRectangle((int)mini_x, (int)mini_y, (int)mini_w, (int)mini_h, (Color){18, 24, 30, 210});
    DrawRectangleLines((int)mini_x, (int)mini_y, (int)mini_w, (int)mini_h, (Color){140, 150, 160, 220});

    if (iso_minimap)
    {
        Vector2 top = Render_MinimapProjectPoint(map_min_x, map_min_y, true, min_u, min_v, scale, pad_x, pad_y);
        Vector2 right = Render_MinimapProjectPoint(map_max_x, map_min_y, true, min_u, min_v, scale, pad_x, pad_y);
        Vector2 bottom = Render_MinimapProjectPoint(map_max_x, map_max_y, true, min_u, min_v, scale, pad_x, pad_y);
        Vector2 left = Render_MinimapProjectPoint(map_min_x, map_max_y, true, min_u, min_v, scale, pad_x, pad_y);
        DrawTriangle(top, right, left, (Color){28, 40, 48, 210});
        DrawTriangle(bottom, right, left, (Color){28, 40, 48, 210});
        DrawLineV(top, right, (Color){140, 150, 160, 220});
        DrawLineV(right, bottom, (Color){140, 150, 160, 220});
        DrawLineV(bottom, left, (Color){140, 150, 160, 220});
        DrawLineV(left, top, (Color){140, 150, 160, 220});
    }

    for (int i = 0; i < game->building_count; ++i)
    {
        const Building *b = &game->buildings[i];
        if (!b->active)
        {
            continue;
        }

        Color c = (b->owner_id == 0) ? (Color){170, 130, 90, 255} : (Color){170, 80, 80, 255};
        float bx = WORLD_ORIGIN_X + (b->tx + b->width * 0.5f) * TILE_SIZE;
        float by = WORLD_ORIGIN_Y + (b->ty + b->height * 0.5f) * TILE_SIZE;
        Vector2 p = Render_MinimapProjectPoint(
            bx,
            by,
            iso_minimap,
            min_u,
            min_v,
            scale,
            pad_x,
            pad_y
        );
        int size = iso_minimap ? 3 : 4;
        DrawRectangle((int)(p.x - size * 0.5f), (int)(p.y - size * 0.5f), size, size, c);
    }

    for (int i = 0; i < game->resource_count; ++i)
    {
        const ResourceNode *r = &game->resources[i];
        if (!r->active)
        {
            continue;
        }

        float rx = WORLD_ORIGIN_X + (r->tx + 0.5f) * TILE_SIZE;
        float ry = WORLD_ORIGIN_Y + (r->ty + 0.5f) * TILE_SIZE;
        Vector2 p = Render_MinimapProjectPoint(
            rx,
            ry,
            iso_minimap,
            min_u,
            min_v,
            scale,
            pad_x,
            pad_y
        );
        DrawRectangle((int)p.x, (int)p.y, 2, 2, Render_ColorForResourceType(r->type));
    }

    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *u = &game->units[i];
        if (!u->active)
        {
            continue;
        }

        Color c = (u->owner_id == 0) ? (Color){90, 180, 255, 255} : (Color){230, 95, 95, 255};
        Vector2 p = Render_MinimapProjectPoint(
            u->wx + WORLD_ORIGIN_X + TILE_SIZE * 0.5f,
            u->wy + WORLD_ORIGIN_Y + TILE_SIZE * 0.5f,
            iso_minimap,
            min_u,
            min_v,
            scale,
            pad_x,
            pad_y
        );
        DrawRectangle((int)p.x, (int)p.y, 2, 2, c);
    }

    Rectangle camera_view = WorldCamera_GetViewRect(&game->world_camera);
    Rectangle world_area = map_bounds;
    float view_map_x = camera_view.x + (float)WORLD_ORIGIN_X;
    float view_map_y = camera_view.y + (float)WORLD_ORIGIN_Y;
    if (iso_minimap)
    {
        float wx0 = view_map_x;
        float wy0 = view_map_y;
        float wx1 = view_map_x + camera_view.width;
        float wy1 = view_map_y + camera_view.height;

        Vector2 top_left = Render_MinimapProjectPoint(wx0, wy0, true, min_u, min_v, scale, pad_x, pad_y);
        Vector2 top_right = Render_MinimapProjectPoint(wx1, wy0, true, min_u, min_v, scale, pad_x, pad_y);
        Vector2 bottom_right = Render_MinimapProjectPoint(wx1, wy1, true, min_u, min_v, scale, pad_x, pad_y);
        Vector2 bottom_left = Render_MinimapProjectPoint(wx0, wy1, true, min_u, min_v, scale, pad_x, pad_y);

        DrawLineEx(top_left, top_right, 1.5f, (Color){245, 245, 200, 235});
        DrawLineEx(top_right, bottom_right, 1.5f, (Color){245, 245, 200, 235});
        DrawLineEx(bottom_right, bottom_left, 1.5f, (Color){245, 245, 200, 235});
        DrawLineEx(bottom_left, top_left, 1.5f, (Color){245, 245, 200, 235});
        return;
    }

    float view_x0 = view_map_x > world_area.x ? view_map_x : world_area.x;
    float view_y0 = view_map_y > world_area.y ? view_map_y : world_area.y;
    float view_x1 = (view_map_x + camera_view.width) < (world_area.x + world_area.width)
                        ? (view_map_x + camera_view.width)
                        : (world_area.x + world_area.width);
    float view_y1 = (view_map_y + camera_view.height) < (world_area.y + world_area.height)
                        ? (view_map_y + camera_view.height)
                        : (world_area.y + world_area.height);
    float clamped_view_w = view_x1 - view_x0;
    float clamped_view_h = view_y1 - view_y0;
    if (clamped_view_w < 1.0f)
    {
        clamped_view_w = 1.0f;
    }
    if (clamped_view_h < 1.0f)
    {
        clamped_view_h = 1.0f;
    }

    float vx = pad_x + ((view_x0 - world_area.x) / map_w_px) * draw_w;
    float vy = pad_y + ((view_y0 - world_area.y) / map_h_px) * draw_h;
    float vw = (clamped_view_w / map_w_px) * draw_w;
    float vh = (clamped_view_h / map_h_px) * draw_h;
    DrawRectangleLinesEx((Rectangle){vx, vy, vw, vh}, 1.5f, (Color){245, 245, 200, 235});
}

static Vector2 Render_MinimapProjectPoint(
    float world_x,
    float world_y,
    bool isometric,
    float min_u,
    float min_v,
    float scale,
    float pad_x,
    float pad_y
)
{
    float u = world_x;
    float v = world_y;
    if (isometric)
    {
        u = world_x - world_y;
        v = (world_x + world_y) * 0.5f;
    }
    return (Vector2){
        pad_x + (u - min_u) * scale,
        pad_y + (v - min_v) * scale
    };
}
