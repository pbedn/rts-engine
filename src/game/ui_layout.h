#ifndef UI_LAYOUT_H
#define UI_LAYOUT_H

#include "raylib.h"

// Pure layout helpers that compute UI rectangles for current virtual screen size.
typedef struct
{
    Rectangle top_bar;
    Rectangle bottom_bar;
    Rectangle scene_button;
    Rectangle minimap;
    Rectangle info_panel;
    Rectangle actions_panel;
} UiHudLayout;

typedef struct
{
    Rectangle frame;
    Rectangle header;
    Rectangle body;
    Rectangle footer;
} UiWindowLayout;

UiHudLayout UiLayout_GetHudLayout(void);
UiWindowLayout UiLayout_GetWindowLayout(float width, float height, float header_h, float footer_h);
Rectangle UiLayout_GetGridSlot(Rectangle area, int cols, int rows, int index, float gap);

Rectangle UiLayout_GetMenuPanel(void);
Rectangle UiLayout_GetMenuMonitorButton(void);
Rectangle UiLayout_GetMenuLaptopButton(void);
Rectangle UiLayout_GetMenuEditorButton(void);
Rectangle UiLayout_GetMenuStartButton(void);
Rectangle UiLayout_GetMenuExitButton(void);
UiWindowLayout UiLayout_GetMenuMapPickerWindow(void);
Rectangle UiLayout_GetMenuMapListRect(void);
Rectangle UiLayout_GetMenuMapRowRect(int index);
Rectangle UiLayout_GetMenuMapStartButton(void);
Rectangle UiLayout_GetMenuMapCancelButton(void);
Rectangle UiLayout_GetSceneSwitchButton(void);
Rectangle UiLayout_GetMinimapRect(void);
Rectangle UiLayout_GetInfoPanelRect(void);
Rectangle UiLayout_GetCommandPanelRect(void);
Rectangle UiLayout_GetCommandButtonRect(int index);
int UiLayout_GetBottomPanelY(void);
bool UiLayout_IsPointOverHud(Vector2 point);

#endif
