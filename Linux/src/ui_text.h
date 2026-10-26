#ifndef UI_TEXT_H
#define UI_TEXT_H

#include <stdint.h>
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
void UIDrawTextToPixels(
    uint32_t* pixels,
    int width,
    int height,
    int x,
    int y,
    const char* text,
    int scale,
    uint32_t color
);

#endif
