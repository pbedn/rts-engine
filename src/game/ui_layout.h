#ifndef UI_LAYOUT_H
#define UI_LAYOUT_H

#include "raylib.h"

Rectangle UiLayout_GetMenuPanel(void);
Rectangle UiLayout_GetMenuMonitorButton(void);
Rectangle UiLayout_GetMenuLaptopButton(void);
Rectangle UiLayout_GetMenuStartButton(void);
Rectangle UiLayout_GetSceneSwitchButton(void);
Rectangle UiLayout_GetMinimapRect(void);
int UiLayout_GetBottomPanelY(void);
bool UiLayout_IsPointOverHud(Vector2 point);

#endif
