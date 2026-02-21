#ifndef TEXT_BOX_H
#define TEXT_BOX_H

#include <stdbool.h>

typedef struct
{
    char text[64];
    int max_len;
    bool active;
} TextBoxState;

void TextBox_Init(TextBoxState *box, const char *initial_text);
void TextBox_BeginEdit(TextBoxState *box);
void TextBox_EndEdit(TextBoxState *box);
void TextBox_AppendChar(TextBoxState *box, char c);
void TextBox_Backspace(TextBoxState *box);

#endif
