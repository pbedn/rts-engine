#include "ui_layout.h"

#include "constants.h"
#include "ui_scale.h"

Rectangle UiLayout_GetMenuPanel(void)
{
    float panel_w = 760.0f;
    float panel_h = 360.0f;
    float panel_x = (UiScale_GetVirtualWidth() - panel_w) * 0.5f;
    float panel_y = (UiScale_GetVirtualHeight() - panel_h) * 0.5f;
    return (Rectangle){panel_x, panel_y, panel_w, panel_h};
}

Rectangle UiLayout_GetMenuMonitorButton(void)
{
    Rectangle panel = UiLayout_GetMenuPanel();
    return (Rectangle){panel.x + 40.0f, panel.y + 110.0f, panel.width - 80.0f, 56.0f};
}

Rectangle UiLayout_GetMenuLaptopButton(void)
{
    Rectangle panel = UiLayout_GetMenuPanel();
    return (Rectangle){panel.x + 40.0f, panel.y + 190.0f, panel.width - 80.0f, 56.0f};
}

Rectangle UiLayout_GetMenuStartButton(void)
{
    Rectangle panel = UiLayout_GetMenuPanel();
    return (Rectangle){panel.x + panel.width - 210.0f, panel.y + panel.height - 70.0f, 170.0f, 42.0f};
}

Rectangle UiLayout_GetSceneSwitchButton(void)
{
    return (Rectangle){
        (float)HUD_SCENE_BUTTON_X,
        (float)HUD_SCENE_BUTTON_Y,
        (float)HUD_SCENE_BUTTON_W,
        (float)HUD_SCENE_BUTTON_H
    };
}

Rectangle UiLayout_GetMinimapRect(void)
{
    int bottom_y = UiLayout_GetBottomPanelY();
    return (Rectangle){
        12.0f,
        (float)(bottom_y + 12),
        260.0f,
        (float)(HUD_BOTTOM_PANEL_HEIGHT - 24)
    };
}

int UiLayout_GetBottomPanelY(void)
{
    return UiScale_GetVirtualHeight() - HUD_BOTTOM_PANEL_HEIGHT;
}

bool UiLayout_IsPointOverHud(Vector2 point)
{
    return point.y < HUD_TOP_PANEL_HEIGHT || point.y >= UiLayout_GetBottomPanelY();
}
