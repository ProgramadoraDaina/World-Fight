#include "infra/SdlContext.h"

#include <SDL3_ttf/SDL_ttf.h>

#include <stdexcept>
#include <string>

using namespace std;

namespace wf::infra {

namespace {

[[noreturn]] void fail(const char* what) {
    throw runtime_error(string(what) + ": " + SDL_GetError());
}

}  // namespace

SdlContext::SdlContext() {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        fail("SDL_Init failed");
    }
    // A partir de aquí el destructor no se ejecuta si el constructor lanza, así que se limpia a mano.
    try {
        if (!TTF_Init()) {
            fail("TTF_Init failed");
        }
        try {
            SDL_Window* rawWindow = nullptr;
            SDL_Renderer* rawRenderer = nullptr;
            if (!SDL_CreateWindowAndRenderer("World Fight", kLogicalWidth, kLogicalHeight,
                                             SDL_WINDOW_RESIZABLE, &rawWindow, &rawRenderer)) {
                fail("SDL_CreateWindowAndRenderer failed");
            }
            window_.reset(rawWindow);
            renderer_.reset(rawRenderer);

            if (!SDL_SetRenderLogicalPresentation(renderer_.get(), kLogicalWidth, kLogicalHeight,
                                                  SDL_LOGICAL_PRESENTATION_LETTERBOX)) {
                fail("SDL_SetRenderLogicalPresentation failed");
            }
            vsyncEnabled_ = SDL_SetRenderVSync(renderer_.get(), 1);
            if (!vsyncEnabled_) {
                SDL_Log("VSync unavailable (%s); falling back to a frame cap", SDL_GetError());
            }
        } catch (...) {
            renderer_.reset();
            window_.reset();
            TTF_Quit();
            throw;
        }
    } catch (...) {
        SDL_Quit();
        throw;
    }
}

SdlContext::~SdlContext() {
    renderer_.reset();
    window_.reset();
    TTF_Quit();
    SDL_Quit();
}

}  // namespace wf::infra
