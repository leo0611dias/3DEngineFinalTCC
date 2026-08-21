#ifndef INIT_AND_DESTROY_H
#define INIT_AND_DESTROY_H

#include <SDL2/SDL.h>

int initialize_window(SDL_Window** window, SDL_Renderer** renderer);
void destroy_window(SDL_Window* window, SDL_Renderer* renderer);

#endif
