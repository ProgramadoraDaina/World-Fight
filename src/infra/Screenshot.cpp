#include "infra/Screenshot.h"

#include <memory>
#include <stdexcept>

namespace wf::infra {

void saveScreenshot(SDL_Renderer& renderer, const std::string& path) {
    struct Deleter {
        void operator()(SDL_Surface* s) const noexcept { SDL_DestroySurface(s); }
    };
    const std::unique_ptr<SDL_Surface, Deleter> surface(SDL_RenderReadPixels(&renderer, nullptr));
    if (!surface) {
        throw std::runtime_error(std::string("SDL_RenderReadPixels failed: ") + SDL_GetError());
    }
    if (!SDL_SaveBMP(surface.get(), path.c_str())) {
        throw std::runtime_error("Failed to save screenshot '" + path + "': " + SDL_GetError());
    }
}

}  // namespace wf::infra
