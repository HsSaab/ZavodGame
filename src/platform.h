#pragma once
#define SDL_MAIN_HANDLED
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#elif __has_include(<SDL.h>)
#include <SDL.h>
#else
// Minimal declarations for Linux x86-64 systems with only the SDL2 runtime.
#if !defined(__linux__) || !defined(__x86_64__)
#error Install SDL2 development headers
#endif
struct SDL_Rect;
struct SDL_Window;
struct SDL_Texture;
struct SDL_Renderer;
union SDL_Event {
  unsigned type;
  unsigned long long bytes[7];
};
extern "C" {
int SDL_Init(unsigned);
void SDL_SetMainReady();
void SDL_Quit();
SDL_Window *SDL_CreateWindow(const char *, int, int, int, int, unsigned);
SDL_Renderer *SDL_CreateRenderer(SDL_Window *, int, unsigned);
SDL_Texture *SDL_CreateTexture(SDL_Renderer *, unsigned, int, int, int);
int SDL_UpdateTexture(SDL_Texture *, const void *, const void *, int);
int SDL_RenderClear(SDL_Renderer *);
int SDL_RenderCopy(SDL_Renderer *, SDL_Texture *, const void *, const void *);
void SDL_RenderPresent(SDL_Renderer *);
void SDL_DestroyWindow(SDL_Window *);
void SDL_DestroyRenderer(SDL_Renderer *);
void SDL_DestroyTexture(SDL_Texture *);
unsigned SDL_GetMouseState(int *, int *);
const unsigned char *SDL_GetKeyboardState(int *);
void SDL_StartTextInput();
void SDL_StopTextInput();
void SDL_SetWindowSize(SDL_Window *, int, int);
int SDL_SetWindowFullscreen(SDL_Window *, unsigned);
void SDL_GetWindowSize(SDL_Window *, int *, int *);
int SDL_RenderSetVSync(SDL_Renderer *, int);
int SDL_GetScancodeFromName(const char *);
const char *SDL_GetScancodeName(int);
char *SDL_GetBasePath();
void SDL_free(void *);
int SDL_PollEvent(SDL_Event *);
void SDL_Delay(unsigned);
const char *SDL_GetError();
}
#endif
