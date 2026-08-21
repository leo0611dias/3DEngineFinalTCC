#ifndef UI_TEXT_H
#define UI_TEXT_H

#include <SDL2/SDL.h>

int UIMeasureText(const char* text, int scale);
void UIDrawText(
    SDL_Renderer* renderer,
    int x,
    int y,
    const char* text,
    int scale,
    SDL_Color color
);

#endif
