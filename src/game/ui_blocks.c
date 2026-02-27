/*
    Reusable UI block drawing primitives.
*/
#include "ui_blocks.h"

static int UiBlocks_FitFontSize(const char *text, int max_width, int desired, int minimum)
{
    int size = desired;
    while (size > minimum && MeasureText(text, size) > max_width)
    {
        size--;
    }
    return size;
}

void UiBlocks_DrawPanel(Rectangle rect, Color fill, Color light, Color dark)
{
    DrawRectangleRec(rect, fill);
    DrawRectangleLinesEx(rect, 2.0f, dark);
    DrawLineEx((Vector2){rect.x, rect.y}, (Vector2){rect.x + rect.width, rect.y}, 2.0f, light);
    DrawLineEx((Vector2){rect.x, rect.y}, (Vector2){rect.x, rect.y + rect.height}, 2.0f, light);
    DrawLineEx((Vector2){rect.x + rect.width, rect.y}, (Vector2){rect.x + rect.width, rect.y + rect.height}, 2.0f, dark);
    DrawLineEx((Vector2){rect.x, rect.y + rect.height}, (Vector2){rect.x + rect.width, rect.y + rect.height}, 2.0f, dark);
}

void UiBlocks_DrawLabel(Rectangle bounds, const char *text, int font_size, Color color, bool centered)
{
    if (!text)
    {
        return;
    }

    int fs = UiBlocks_FitFontSize(text, (int)bounds.width - 8, font_size, 10);
    int x = (int)bounds.x + 4;
    if (centered)
    {
        x = (int)(bounds.x + (bounds.width - MeasureText(text, fs)) * 0.5f);
    }
    int y = (int)(bounds.y + (bounds.height - fs) * 0.5f);
    DrawText(text, x, y, fs, color);
}

void UiBlocks_DrawButton(Rectangle rect, const char *title, const char *hotkey, bool active, bool disabled, bool hovered)
{
    Color fill = (Color){73, 58, 43, 248};
    Color light = (Color){184, 154, 108, 255};
    Color dark = (Color){31, 24, 16, 255};
    Color title_color = (Color){242, 225, 186, 255};
    Color hotkey_color = (Color){214, 198, 160, 255};

    if (active)
    {
        fill = (Color){111, 79, 42, 248};
        light = (Color){218, 186, 125, 255};
    }
    if (hovered && !disabled)
    {
        fill.r += 16;
        fill.g += 16;
        fill.b += 16;
    }
    if (disabled)
    {
        fill = (Color){52, 47, 40, 230};
        light = (Color){96, 88, 78, 230};
        dark = (Color){30, 28, 24, 230};
        title_color = (Color){144, 136, 122, 230};
        hotkey_color = (Color){132, 126, 114, 220};
    }

    UiBlocks_DrawPanel(rect, fill, light, dark);

    if (title)
    {
        Rectangle title_rect = {rect.x + 3.0f, rect.y + 4.0f, rect.width - 6.0f, rect.height * 0.54f};
        UiBlocks_DrawLabel(title_rect, title, 17, title_color, true);
    }
    if (hotkey)
    {
        Rectangle hotkey_rect = {rect.x + 3.0f, rect.y + rect.height * 0.56f, rect.width - 6.0f, rect.height * 0.40f};
        UiBlocks_DrawLabel(hotkey_rect, hotkey, 14, hotkey_color, true);
    }
}
