#pragma once

#include <SDL3/SDL.h>

#include <string>

namespace wf::infra {

// Herramienta de desarrollo: guarda como BMP lo renderizado actualmente (llamar antes de
// SDL_RenderPresent).
// Lanza std::runtime_error si falla.
void saveScreenshot(SDL_Renderer& renderer, const std::string& path);

}  // namespace wf::infra
