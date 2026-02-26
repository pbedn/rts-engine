/*
    Render asset registry implementation.

    Textures are not loaded yet. This file centralizes planned texture paths and
    sprite metadata so render code can adopt sprite ids before the real atlas
    pipeline is introduced.
*/

#include "render_assets.h"
#include <stddef.h>

static const RenderTextureDef g_render_textures[RENDER_TEXTURE_COUNT] = {
    [RENDER_TEXTURE_NONE] = {
        .path = NULL,
        .planned_only = true
    },
    [RENDER_TEXTURE_UI_AOE1_HUD] = {
        .path = "res/aoe1hud.png",
        .planned_only = true
    }
};

static const RenderSpriteDef g_render_sprites[RENDER_SPRITE_COUNT] = {
    [RENDER_SPRITE_NONE] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {0},
        .has_texture_region = false
    },
    [RENDER_SPRITE_RESOURCE_FOOD] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {16.0f, 16.0f},
        .has_texture_region = false
    },
    [RENDER_SPRITE_RESOURCE_WOOD] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {16.0f, 16.0f},
        .has_texture_region = false
    },
    [RENDER_SPRITE_RESOURCE_STONE] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {16.0f, 16.0f},
        .has_texture_region = false
    },
    [RENDER_SPRITE_RESOURCE_GOLD] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {16.0f, 16.0f},
        .has_texture_region = false
    },
    [RENDER_SPRITE_UNIT_VILLAGER] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {16.0f, 28.0f},
        .has_texture_region = false
    },
    [RENDER_SPRITE_BUILDING_TOWN_CENTER] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {32.0f, 48.0f},
        .has_texture_region = false
    },
    [RENDER_SPRITE_BUILDING_HOUSE] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {16.0f, 32.0f},
        .has_texture_region = false
    },
    [RENDER_SPRITE_BUILDING_STORAGE_PIT] = {
        .texture_id = RENDER_TEXTURE_NONE,
        .source_rect = {0},
        .anchor_pixels = {16.0f, 24.0f},
        .has_texture_region = false
    }
};

const RenderTextureDef *RenderAssets_GetTextureDef(RenderTextureId id)
{
    if (id < 0 || id >= RENDER_TEXTURE_COUNT)
    {
        return NULL;
    }
    return &g_render_textures[id];
}

const RenderSpriteDef *RenderAssets_GetSpriteDef(RenderSpriteId id)
{
    if (id < 0 || id >= RENDER_SPRITE_COUNT)
    {
        return NULL;
    }
    return &g_render_sprites[id];
}

void RenderAssets_DrawSpritePlaceholderRect(RenderSpriteId sprite_id, Rectangle dest_rect, Color fill, Color border)
{
    const RenderSpriteDef *sprite = RenderAssets_GetSpriteDef(sprite_id);
    (void)sprite;

    DrawRectangleRec(dest_rect, fill);
    DrawRectangleLinesEx(dest_rect, 1.0f, border);
}
