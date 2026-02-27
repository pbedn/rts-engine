/*
    Rectangle layout/container helpers for HUD and menu composition.
*/
#include "ui_containers.h"

Rectangle UiContainer_Pad(Rectangle rect, float padding)
{
    Rectangle out = rect;
    out.x += padding;
    out.y += padding;
    out.width -= padding * 2.0f;
    out.height -= padding * 2.0f;
    if (out.width < 0.0f)
    {
        out.width = 0.0f;
    }
    if (out.height < 0.0f)
    {
        out.height = 0.0f;
    }
    return out;
}

UiContainer UiContainer_MakeVertical(Rectangle bounds, int count, float gap)
{
    UiContainer c = {0};
    c.bounds = bounds;
    c.count = (count > 0) ? count : 1;
    c.gap = gap;
    c.vertical = true;
    return c;
}

UiContainer UiContainer_MakeHorizontal(Rectangle bounds, int count, float gap)
{
    UiContainer c = {0};
    c.bounds = bounds;
    c.count = (count > 0) ? count : 1;
    c.gap = gap;
    c.vertical = false;
    return c;
}

Rectangle UiContainer_GetSlot(const UiContainer *container, int index)
{
    if (!container)
    {
        return (Rectangle){0};
    }

    int count = (container->count > 0) ? container->count : 1;
    if (index < 0)
    {
        index = 0;
    }
    if (index >= count)
    {
        index = count - 1;
    }

    Rectangle rect = container->bounds;
    if (container->vertical)
    {
        float slot_h = (rect.height - container->gap * (count - 1)) / (float)count;
        rect.y += index * (slot_h + container->gap);
        rect.height = slot_h;
    }
    else
    {
        float slot_w = (rect.width - container->gap * (count - 1)) / (float)count;
        rect.x += index * (slot_w + container->gap);
        rect.width = slot_w;
    }
    return rect;
}

Rectangle UiContainer_TakeTop(Rectangle *rect, float height, float gap)
{
    if (!rect)
    {
        return (Rectangle){0};
    }

    if (height < 0.0f)
    {
        height = 0.0f;
    }
    if (height > rect->height)
    {
        height = rect->height;
    }

    Rectangle slice = {rect->x, rect->y, rect->width, height};
    rect->y += height + gap;
    rect->height -= height + gap;
    if (rect->height < 0.0f)
    {
        rect->height = 0.0f;
    }
    return slice;
}

Rectangle UiContainer_TakeBottom(Rectangle *rect, float height, float gap)
{
    if (!rect)
    {
        return (Rectangle){0};
    }

    if (height < 0.0f)
    {
        height = 0.0f;
    }
    if (height > rect->height)
    {
        height = rect->height;
    }

    Rectangle slice = {rect->x, rect->y + rect->height - height, rect->width, height};
    rect->height -= height + gap;
    if (rect->height < 0.0f)
    {
        rect->height = 0.0f;
    }
    return slice;
}

Rectangle UiContainer_TakeLeft(Rectangle *rect, float width, float gap)
{
    if (!rect)
    {
        return (Rectangle){0};
    }

    if (width < 0.0f)
    {
        width = 0.0f;
    }
    if (width > rect->width)
    {
        width = rect->width;
    }

    Rectangle slice = {rect->x, rect->y, width, rect->height};
    rect->x += width + gap;
    rect->width -= width + gap;
    if (rect->width < 0.0f)
    {
        rect->width = 0.0f;
    }
    return slice;
}

Rectangle UiContainer_TakeRight(Rectangle *rect, float width, float gap)
{
    if (!rect)
    {
        return (Rectangle){0};
    }

    if (width < 0.0f)
    {
        width = 0.0f;
    }
    if (width > rect->width)
    {
        width = rect->width;
    }

    Rectangle slice = {rect->x + rect->width - width, rect->y, width, rect->height};
    rect->width -= width + gap;
    if (rect->width < 0.0f)
    {
        rect->width = 0.0f;
    }
    return slice;
}
