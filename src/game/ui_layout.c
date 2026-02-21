#include "ui_layout.h"

#include "constants.h"
#include "ui_containers.h"
#include "ui_scale.h"

static Rectangle UiLayout_GetMenuContentRect(void)
{
    Rectangle panel = UiLayout_GetMenuPanel();
    return UiContainer_Pad(panel, 24.0f);
}

static Rectangle UiLayout_GetMenuRow(int index)
{
    UiContainer rows = UiContainer_MakeVertical(UiLayout_GetMenuContentRect(), 5, 10.0f);
    return UiContainer_GetSlot(&rows, index);
}

UiHudLayout UiLayout_GetHudLayout(void)
{
    UiHudLayout layout = {0};
    float vw = (float)UiScale_GetVirtualWidth();
    float vh = (float)UiScale_GetVirtualHeight();

    layout.top_bar = (Rectangle){0.0f, 0.0f, vw, (float)HUD_TOP_PANEL_HEIGHT};
    layout.bottom_bar = (Rectangle){0.0f, vh - HUD_BOTTOM_PANEL_HEIGHT, vw, (float)HUD_BOTTOM_PANEL_HEIGHT};
    layout.scene_button = (Rectangle){vw * 0.5f - 110.0f, 10.0f, 220.0f, 34.0f};
    layout.minimap = (Rectangle){18.0f, layout.bottom_bar.y + 20.0f, 254.0f, HUD_BOTTOM_PANEL_HEIGHT - 40.0f};
    float right_x = layout.minimap.x + layout.minimap.width + 18.0f;
    float right_w = vw - right_x - 18.0f;
    layout.info_panel = (Rectangle){right_x, layout.bottom_bar.y + 16.0f, right_w * 0.60f - 6.0f, HUD_BOTTOM_PANEL_HEIGHT - 32.0f};
    layout.actions_panel = (Rectangle){layout.info_panel.x + layout.info_panel.width + 12.0f, layout.info_panel.y, right_w * 0.40f - 6.0f, layout.info_panel.height};
    return layout;
}

UiWindowLayout UiLayout_GetWindowLayout(float width, float height, float header_h, float footer_h)
{
    UiWindowLayout window = {0};
    float vw = (float)UiScale_GetVirtualWidth();
    float vh = (float)UiScale_GetVirtualHeight();
    float x = (vw - width) * 0.5f;
    float y = (vh - height) * 0.5f;

    window.frame = (Rectangle){x, y, width, height};
    window.header = (Rectangle){x, y, width, header_h};
    window.footer = (Rectangle){x, y + height - footer_h, width, footer_h};
    window.body = (Rectangle){x, y + header_h, width, height - header_h - footer_h};
    return window;
}

Rectangle UiLayout_GetGridSlot(Rectangle area, int cols, int rows, int index, float gap)
{
    if (cols <= 0 || rows <= 0)
    {
        return (Rectangle){0};
    }
    if (index < 0)
    {
        index = 0;
    }
    int max_index = cols * rows - 1;
    if (index > max_index)
    {
        index = max_index;
    }

    int col = index % cols;
    int row = index / cols;
    float slot_w = (area.width - gap * (cols + 1)) / cols;
    float slot_h = (area.height - gap * (rows + 1)) / rows;
    float x = area.x + gap + col * (slot_w + gap);
    float y = area.y + gap + row * (slot_h + gap);
    return (Rectangle){x, y, slot_w, slot_h};
}

Rectangle UiLayout_GetMenuPanel(void)
{
    return UiLayout_GetWindowLayout(760.0f, 360.0f, 94.0f, 70.0f).frame;
}

Rectangle UiLayout_GetMenuMonitorButton(void)
{
    Rectangle row = UiLayout_GetMenuRow(1);
    return row;
}

Rectangle UiLayout_GetMenuLaptopButton(void)
{
    Rectangle row = UiLayout_GetMenuRow(2);
    return row;
}

Rectangle UiLayout_GetMenuStartButton(void)
{
    Rectangle row = UiLayout_GetMenuRow(3);
    UiContainer split = UiContainer_MakeHorizontal(row, 3, 14.0f);
    return UiContainer_GetSlot(&split, 1);
}

Rectangle UiLayout_GetMenuEditorButton(void)
{
    Rectangle row = UiLayout_GetMenuRow(3);
    UiContainer split = UiContainer_MakeHorizontal(row, 3, 14.0f);
    return UiContainer_GetSlot(&split, 0);
}

Rectangle UiLayout_GetMenuExitButton(void)
{
    Rectangle row = UiLayout_GetMenuRow(3);
    UiContainer split = UiContainer_MakeHorizontal(row, 3, 14.0f);
    return UiContainer_GetSlot(&split, 2);
}

UiWindowLayout UiLayout_GetMenuMapPickerWindow(void)
{
    return UiLayout_GetWindowLayout(680.0f, 460.0f, 72.0f, 70.0f);
}

Rectangle UiLayout_GetMenuMapListRect(void)
{
    UiWindowLayout window = UiLayout_GetMenuMapPickerWindow();
    return UiContainer_Pad(window.body, 18.0f);
}

Rectangle UiLayout_GetMenuMapRowRect(int index)
{
    if (index < 0)
    {
        index = 0;
    }

    Rectangle list = UiLayout_GetMenuMapListRect();
    const float gap = 6.0f;
    const float row_h = 34.0f;
    return (Rectangle){list.x, list.y + index * (row_h + gap), list.width, row_h};
}

Rectangle UiLayout_GetMenuMapStartButton(void)
{
    UiWindowLayout window = UiLayout_GetMenuMapPickerWindow();
    return (Rectangle){window.footer.x + window.footer.width - 252.0f, window.footer.y + 14.0f, 228.0f, 42.0f};
}

Rectangle UiLayout_GetMenuMapCancelButton(void)
{
    UiWindowLayout window = UiLayout_GetMenuMapPickerWindow();
    return (Rectangle){window.footer.x + 24.0f, window.footer.y + 14.0f, 170.0f, 42.0f};
}

Rectangle UiLayout_GetSceneSwitchButton(void)
{
    return UiLayout_GetHudLayout().scene_button;
}

Rectangle UiLayout_GetMinimapRect(void)
{
    return UiLayout_GetHudLayout().minimap;
}

Rectangle UiLayout_GetCommandPanelRect(void)
{
    return UiLayout_GetHudLayout().actions_panel;
}

Rectangle UiLayout_GetCommandButtonRect(int index)
{
    return UiLayout_GetGridSlot(UiLayout_GetCommandPanelRect(), 2, 3, index, 8.0f);
}

Rectangle UiLayout_GetInfoPanelRect(void)
{
    return UiLayout_GetHudLayout().info_panel;
}

int UiLayout_GetBottomPanelY(void)
{
    return (int)UiLayout_GetHudLayout().bottom_bar.y;
}

bool UiLayout_IsPointOverHud(Vector2 point)
{
    return point.y < HUD_TOP_PANEL_HEIGHT || point.y >= UiLayout_GetBottomPanelY();
}
