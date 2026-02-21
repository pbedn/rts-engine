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
    float w = 220.0f;
    float h = 34.0f;
    float x = (float)UiScale_GetVirtualWidth() * 0.5f - w * 0.5f;
    float y = 10.0f;
    return (Rectangle){
        x,
        y,
        w,
        h
    };
}

Rectangle UiLayout_GetMinimapRect(void)
{
    int bottom_y = UiLayout_GetBottomPanelY();
    return (Rectangle){
        18.0f,
        (float)(bottom_y + 20),
        254.0f,
        (float)(HUD_BOTTOM_PANEL_HEIGHT - 40)
    };
}

Rectangle UiLayout_GetCommandPanelRect(void)
{
    Rectangle minimap = UiLayout_GetMinimapRect();
    int bottom_y = UiLayout_GetBottomPanelY();
    float x = minimap.x + minimap.width + 18.0f;
    float y = (float)bottom_y + 16.0f;
    float w = (float)UiScale_GetVirtualWidth() - x - 18.0f;
    float h = (float)HUD_BOTTOM_PANEL_HEIGHT - 32.0f;
    return (Rectangle){x, y, w, h};
}

Rectangle UiLayout_GetCommandButtonRect(int index)
{
    Rectangle panel = UiLayout_GetCommandPanelRect();
    if (index < 0) index = 0;
    if (index > 8) index = 8;

    int col = index % 3;
    int row = index / 3;
    float gap = 10.0f;
    float button_w = (panel.width - gap * 4.0f) / 3.0f;
    float button_h = (panel.height - gap * 4.0f) / 3.0f;
    float x = panel.x + gap + col * (button_w + gap);
    float y = panel.y + gap + row * (button_h + gap);
    return (Rectangle){x, y, button_w, button_h};
}

int UiLayout_GetBottomPanelY(void)
{
    return UiScale_GetVirtualHeight() - HUD_BOTTOM_PANEL_HEIGHT;
}

bool UiLayout_IsPointOverHud(Vector2 point)
{
    return point.y < HUD_TOP_PANEL_HEIGHT || point.y >= UiLayout_GetBottomPanelY();
}
