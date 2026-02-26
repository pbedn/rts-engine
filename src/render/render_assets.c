/*
    Render asset registry implementation.

    Textures are not loaded yet. This file centralizes planned texture paths and
    sprite metadata so render code can adopt sprite ids before the real atlas
    pipeline is introduced.
*/

#include "render_assets.h"
#include <stddef.h>
#include <string.h>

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

static Texture2D g_loaded_textures[RENDER_TEXTURE_COUNT];
static bool g_texture_loaded[RENDER_TEXTURE_COUNT];
static bool g_render_assets_initialized = false;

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

void RenderAssets_Init(void)
{
    if (g_render_assets_initialized)
    {
        return;
    }

    memset(g_texture_loaded, 0, sizeof(g_texture_loaded));

    for (int i = 0; i < RENDER_TEXTURE_COUNT; ++i)
    {
        const RenderTextureDef *def = &g_render_textures[i];
        if (!def->path)
        {
            continue;
        }
        if (!FileExists(def->path))
        {
            continue;
        }

        Texture2D tex = LoadTexture(def->path);
        if (tex.id == 0)
        {
            continue;
        }
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
        g_loaded_textures[i] = tex;
        g_texture_loaded[i] = true;
    }

    g_render_assets_initialized = true;
}

void RenderAssets_Shutdown(void)
{
    if (!g_render_assets_initialized)
    {
        return;
    }

    for (int i = 0; i < RENDER_TEXTURE_COUNT; ++i)
    {
        if (!g_texture_loaded[i])
        {
            continue;
        }
        UnloadTexture(g_loaded_textures[i]);
        g_texture_loaded[i] = false;
    }
    g_render_assets_initialized = false;
}

void RenderAssets_DrawSpritePlaceholderRect(RenderSpriteId sprite_id, Rectangle dest_rect, Color fill, Color border)
{
    const RenderSpriteDef *sprite = RenderAssets_GetSpriteDef(sprite_id);
    if (sprite &&
        sprite->texture_id > RENDER_TEXTURE_NONE &&
        sprite->texture_id < RENDER_TEXTURE_COUNT &&
        sprite->has_texture_region &&
        g_texture_loaded[sprite->texture_id])
    {
        Texture2D tex = g_loaded_textures[sprite->texture_id];
        DrawTexturePro(
            tex,
            sprite->source_rect,
            dest_rect,
            (Vector2){0.0f, 0.0f},
            0.0f,
            WHITE
        );
        return;
    }

    DrawRectangleRec(dest_rect, fill);
    DrawRectangleLinesEx(dest_rect, 1.0f, border);
}
