/*
    Resolution-independent virtual viewport scaling and coordinate mapping.
*/
#include "ui_scale.h"

#include "constants.h"

static float g_scale = 1.0f;
static float g_offset_x = 0.0f;
static float g_offset_y = 0.0f;
static int g_view_w = LOGICAL_SCREEN_WIDTH;
static int g_view_h = LOGICAL_SCREEN_HEIGHT;

void UiScale_Update(void)
{
    int screen_w = GetScreenWidth();
    int screen_h = GetScreenHeight();

    float sx = (float)screen_w / (float)LOGICAL_SCREEN_WIDTH;
    float sy = (float)screen_h / (float)LOGICAL_SCREEN_HEIGHT;
    g_scale = (sx < sy) ? sx : sy;
    if (g_scale <= 0.0f)
    {
        g_scale = 1.0f;
    }

    g_view_w = (int)(LOGICAL_SCREEN_WIDTH * g_scale);
    g_view_h = (int)(LOGICAL_SCREEN_HEIGHT * g_scale);
    g_offset_x = (float)(screen_w - g_view_w) * 0.5f;
    g_offset_y = (float)(screen_h - g_view_h) * 0.5f;
}

Camera2D UiScale_GetCamera(void)
{
    Camera2D camera = {0};
    camera.zoom = g_scale;
    camera.offset = (Vector2){g_offset_x, g_offset_y};
    camera.target = (Vector2){0.0f, 0.0f};
    camera.rotation = 0.0f;
    return camera;
}

Vector2 UiScale_ScreenToVirtual(Vector2 screen_point)
{
    return (Vector2){
        (screen_point.x - g_offset_x) / g_scale,
        (screen_point.y - g_offset_y) / g_scale
    };
}

bool UiScale_IsInViewport(Vector2 screen_point)
{
    return screen_point.x >= g_offset_x &&
           screen_point.x <= (g_offset_x + g_view_w) &&
           screen_point.y >= g_offset_y &&
           screen_point.y <= (g_offset_y + g_view_h);
}

int UiScale_GetVirtualWidth(void)
{
    return LOGICAL_SCREEN_WIDTH;
}

int UiScale_GetVirtualHeight(void)
{
    return LOGICAL_SCREEN_HEIGHT;
}
