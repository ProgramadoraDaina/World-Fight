#pragma once

#include <SDL3/SDL.h>

#include <string>

namespace wf::infra {

// Dev tool: saves what is currently rendered (call before SDL_RenderPresent) as a BMP.
// Throws std::runtime_error on failure.
void saveScreenshot(SDL_Renderer& renderer, const std::string& path);

}  // namespace wf::infra
