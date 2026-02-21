#ifndef UI_SCALE_H
#define UI_SCALE_H

#include "raylib.h"

// Virtual-screen scaling and screen<->virtual coordinate transforms.
void UiScale_Update(void);
Camera2D UiScale_GetCamera(void);
Vector2 UiScale_ScreenToVirtual(Vector2 screen_point);
bool UiScale_IsInViewport(Vector2 screen_point);
int UiScale_GetVirtualWidth(void);
int UiScale_GetVirtualHeight(void);

#endif
