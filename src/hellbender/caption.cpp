/* A window's caption. It is made and kept, but it draws nothing */
#include "app.h"
#include "caption.h"

CCaption::CCaption()
{
    child = 0;
    value = 0;
}

void CCaption::set(CTRIWnd *window, int number)
{
    child = window;
    first = number;
    second = number;
    window->openDisplay();
}

int CCaption::getValue()
{
    return value;
}

void CCaption::setValue(int number)
{
    value = number;
}

void CCaption::draw()
{
}
