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

// Dueño RAII del estado de SDL y SDL_ttf, la ventana y el renderer.
// Lanza std::runtime_error (con SDL_GetError()) si algo falla al inicializarse.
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
    // Falso si el renderer no pudo activar vsync; quien llama debe limitar la tasa de cuadros.
    [[nodiscard]] bool vsyncEnabled() const noexcept { return vsyncEnabled_; }
    [[nodiscard]] SDL_Window& window() const noexcept { return *window_; }

private:
    // El orden de declaración importa: el renderer debe destruirse antes que la ventana.
    std::unique_ptr<SDL_Window, WindowDeleter> window_;
    std::unique_ptr<SDL_Renderer, RendererDeleter> renderer_;
    bool vsyncEnabled_ = false;
};

}  // namespace wf::infra
