#ifndef UI_BLOCKS_H
#define UI_BLOCKS_H

#include <stdbool.h>
#include "raylib.h"

// Reusable primitive UI widgets: panel, label and button.
void UiBlocks_DrawPanel(Rectangle rect, Color fill, Color light, Color dark);
void UiBlocks_DrawLabel(Rectangle bounds, const char *text, int font_size, Color color, bool centered);
void UiBlocks_DrawButton(Rectangle rect, const char *title, const char *hotkey, bool active, bool disabled, bool hovered);

#endif
