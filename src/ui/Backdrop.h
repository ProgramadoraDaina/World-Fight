#pragma once

#include <SDL3/SDL.h>

namespace wf::ui {

// Dibuja la textura escalada para cubrir toda la pantalla lógica (se conserva la proporción y
// se recorta el excedente).
void drawCoverBackdrop(SDL_Renderer& renderer, SDL_Texture& texture);

}  // namespace wf::ui
