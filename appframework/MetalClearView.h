#pragma once

struct SDL_Window;
struct MetalClearView;

MetalClearView *CreateMetalClearView( SDL_Window *window, bool drawQuad );
void DestroyMetalClearView( MetalClearView *view );

// True on the first successful GPU submission so the launcher can log it.
bool PresentMetalClearView( MetalClearView *view );
