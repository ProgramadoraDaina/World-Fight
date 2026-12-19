#pragma once

#include <SDL3/SDL.h>

#include <memory>

namespace wf::infra {

struct WindowDeleter {
    void operator()(SDL_Window* window) const noexcept { SDL_DestroyWindow(window); }
};

struct RendererDeleter {
    void operator()(SDL_Renderer* renderer) const noexcept { SDL_DestroyRenderer(renderer); }
};

// RAII owner of the SDL, SDL_ttf state, the window and the renderer.
// Throws std::runtime_error (with SDL_GetError()) if anything fails to initialise.
class SdlContext {
public:
    static constexpr int kLogicalWidth = 1280;
    static constexpr int kLogicalHeight = 720;

    SdlContext();
    ~SdlContext();

    SdlContext(const SdlContext&) = delete;
    SdlContext& operator=(const SdlContext&) = delete;
    SdlContext(SdlContext&&) = delete;
    SdlContext& operator=(SdlContext&&) = delete;

    [[nodiscard]] SDL_Renderer& renderer() const noexcept { return *renderer_; }
    // False if the renderer could not enable vsync; the caller must cap the frame rate.
    [[nodiscard]] bool vsyncEnabled() const noexcept { return vsyncEnabled_; }
    [[nodiscard]] SDL_Window& window() const noexcept { return *window_; }

private:
    // Declaration order matters: the renderer must be destroyed before the window.
    std::unique_ptr<SDL_Window, WindowDeleter> window_;
    std::unique_ptr<SDL_Renderer, RendererDeleter> renderer_;
    bool vsyncEnabled_ = false;
};

}  // namespace wf::infra
