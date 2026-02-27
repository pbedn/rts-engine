/*
    Text box editing state helpers used by menu and editor flows.
*/
#include "text_box.h"

#include <string.h>

void TextBox_Init(TextBoxState *box, const char *initial_text)
{
    if (!box)
    {
        return;
    }

    box->max_len = (int)sizeof(box->text) - 1;
    box->active = false;
    box->text[0] = '\0';

    if (initial_text)
    {
        strncpy(box->text, initial_text, (size_t)box->max_len);
        box->text[box->max_len] = '\0';
    }
}

void TextBox_BeginEdit(TextBoxState *box)
{
    if (!box)
    {
        return;
    }
    box->active = true;
}

void TextBox_EndEdit(TextBoxState *box)
{
    if (!box)
    {
        return;
    }
    box->active = false;
}

void TextBox_AppendChar(TextBoxState *box, char c)
{
    if (!box || !box->active)
    {
        return;
    }

    int len = (int)strlen(box->text);
    if (len >= box->max_len)
    {
        return;
    }

    box->text[len] = c;
    box->text[len + 1] = '\0';
}

void TextBox_Backspace(TextBoxState *box)
{
    if (!box || !box->active)
    {
        return;
    }

    int len = (int)strlen(box->text);
    if (len <= 0)
    {
        return;
    }

    box->text[len - 1] = '\0';
}
