#ifndef UI_CONTAINERS_H
#define UI_CONTAINERS_H

#include <stdbool.h>
#include "raylib.h"

/*
    UI container helpers centralize predictable layout splitting.
    Use these to avoid overlapping UI blocks when resolutions change.
*/

typedef struct
{
    Rectangle bounds;
    int count;
    float gap;
    bool vertical;
} UiContainer;

Rectangle UiContainer_Pad(Rectangle rect, float padding);
UiContainer UiContainer_MakeVertical(Rectangle bounds, int count, float gap);
UiContainer UiContainer_MakeHorizontal(Rectangle bounds, int count, float gap);
Rectangle UiContainer_GetSlot(const UiContainer *container, int index);

Rectangle UiContainer_TakeTop(Rectangle *rect, float height, float gap);
Rectangle UiContainer_TakeBottom(Rectangle *rect, float height, float gap);
Rectangle UiContainer_TakeLeft(Rectangle *rect, float width, float gap);
Rectangle UiContainer_TakeRight(Rectangle *rect, float width, float gap);

#endif
