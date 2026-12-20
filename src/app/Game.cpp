#include "app/Game.h"

#include "infra/Screenshot.h"
#include "ui/InstructionsScene.h"
#include "ui/MenuScene.h"
#include "ui/SceneContext.h"
#include "ui/SelectorScene.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <memory>

namespace wf::app {

Game::Game(GameOptions options)
    : options_(options), sdl_(), textures_(sdl_.renderer(), infra::resolveAssetRoot()), fonts_(infra::resolveAssetRoot()) {
    const ui::SceneContext context{textures_, fonts_, gamepads_, scenes_};
    if (options_.startScene == StartScene::Instructions) {
        scenes_.requestChange(std::make_unique<ui::InstructionsScene>(context));
    } else if (options_.startScene == StartScene::Selector) {
        scenes_.requestChange(std::make_unique<ui::SelectorScene>(context));
    } else {
        scenes_.requestChange(std::make_unique<ui::MenuScene>(context));
    }
    scenes_.applyPendingChange();
}

int Game::run() {
    std::uint64_t previousNs = SDL_GetTicksNS();
    double accumulator = 0.0;
    std::uint64_t frames = 0;

    while (!scenes_.quitRequested()) {
        const std::uint64_t nowNs = SDL_GetTicksNS();
        const double frameSeconds =
            std::min(static_cast<double>(nowNs - previousNs) / 1e9, kMaxFrameSeconds);
        previousNs = nowNs;
        accumulator += frameSeconds;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // Convierte las coordenadas en píxeles de la ventana a coordenadas lógicas (con letterbox).
            SDL_ConvertEventToRenderCoordinates(&sdl_.renderer(), &event);
            if (event.type == SDL_EVENT_QUIT) {
                scenes_.requestQuit();
            } else {
                gamepads_.handleEvent(event);
                if (ui::Scene* scene = scenes_.current()) {
                    scene->handleEvent(event);
                }
            }
        }

        while (accumulator >= kStepSeconds) {
            if (ui::Scene* scene = scenes_.current()) {
                scene->update(kStepSeconds);
            }
            accumulator -= kStepSeconds;
        }

        SDL_Renderer& renderer = sdl_.renderer();
        SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255);
        SDL_RenderClear(&renderer);
        if (ui::Scene* scene = scenes_.current()) {
            scene->render(renderer);
        }
        if (options_.screenshotPath && options_.maxFrames && frames + 1 >= *options_.maxFrames) {
            infra::saveScreenshot(renderer, *options_.screenshotPath);
        }
        SDL_RenderPresent(&renderer);

        scenes_.applyPendingChange();

        // Sin vsync el bucle giraría sin pausa; se limita a ~60 FPS.
        if (!sdl_.vsyncEnabled()) {
            const std::uint64_t elapsedNs = SDL_GetTicksNS() - nowNs;
            if (elapsedNs < kFrameCapNs) {
                SDL_DelayNS(kFrameCapNs - elapsedNs);
            }
        }

        ++frames;
        if (options_.maxFrames && frames >= *options_.maxFrames) {
            break;
        }
    }
    return 0;
}

}  // namespace wf::app
