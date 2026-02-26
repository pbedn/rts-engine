/*
    Render asset registry and sprite descriptors.

    This module is a lightweight foundation for future texture/spritesheet
    loading. For now it exposes stable ids, optional texture metadata, and
    placeholder drawing helpers so render code can move away from hardcoded
    shapes incrementally.
*/

#ifndef RENDER_ASSETS_H
#define RENDER_ASSETS_H

#include <stdbool.h>
#include "raylib.h"

typedef enum
{
    RENDER_TEXTURE_NONE = 0,
    RENDER_TEXTURE_UI_AOE1_HUD,
    RENDER_TEXTURE_COUNT
} RenderTextureId;

typedef enum
{
    RENDER_SPRITE_NONE = 0,
    RENDER_SPRITE_RESOURCE_FOOD,
    RENDER_SPRITE_RESOURCE_WOOD,
    RENDER_SPRITE_RESOURCE_STONE,
    RENDER_SPRITE_RESOURCE_GOLD,
    RENDER_SPRITE_UNIT_VILLAGER,
    RENDER_SPRITE_BUILDING_TOWN_CENTER,
    RENDER_SPRITE_BUILDING_HOUSE,
    RENDER_SPRITE_BUILDING_STORAGE_PIT,
    RENDER_SPRITE_COUNT
} RenderSpriteId;

typedef struct
{
    const char *path;
    bool planned_only;
} RenderTextureDef;

typedef struct
{
    RenderTextureId texture_id;
    Rectangle source_rect;
    Vector2 anchor_pixels;
    bool has_texture_region;
} RenderSpriteDef;

const RenderTextureDef *RenderAssets_GetTextureDef(RenderTextureId id);
const RenderSpriteDef *RenderAssets_GetSpriteDef(RenderSpriteId id);
void RenderAssets_Init(void);
void RenderAssets_Shutdown(void);

/*
    Draws texture-backed sprite when available; otherwise draws a placeholder
    rectangle. Current callers can migrate to sprite ids before art exists.
*/
void RenderAssets_DrawSpritePlaceholderRect(RenderSpriteId sprite_id, Rectangle dest_rect, Color fill, Color border);

#endif
