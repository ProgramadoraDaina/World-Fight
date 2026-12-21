#include "app/Game.h"

#include "core/CharacterSelection.h"
#include "infra/Screenshot.h"
#include "ui/CombatScene.h"
#include "ui/InstructionsScene.h"
#include "ui/LeaderboardScene.h"
#include "ui/MenuScene.h"
#include "ui/SceneContext.h"
#include "ui/SelectorScene.h"
#include "ui/SpriteSheetScene.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <memory>

using namespace std;
using namespace wf::core;
using namespace wf::infra;
using namespace wf::ui;

namespace wf::app {

Game::Game(GameOptions options)
    : options_(options), sdl_(), textures_(sdl_.renderer(), resolveAssetRoot()), fonts_(resolveAssetRoot()),
      leaderboardStore_(LeaderboardStore::forGame(resolveAssetRoot())) {
    const SceneContext context{textures_, fonts_, gamepads_, scenes_, leaderboardStore_, streaks_};
    if (options_.startScene == StartScene::Instructions) {
        scenes_.requestChange(make_unique<InstructionsScene>(context));
    } else if (options_.startScene == StartScene::Selector) {
        scenes_.requestChange(make_unique<SelectorScene>(context));
    } else if (options_.startScene == StartScene::Combat) {
        scenes_.requestChange(make_unique<CombatScene>(context, Matchup{CharacterId::Ryu, CharacterId::Moon},
                                                       options_.forcedStage));
    } else if (options_.startScene == StartScene::Leaderboard) {
        scenes_.requestChange(make_unique<LeaderboardScene>(context));
    } else if (options_.startScene == StartScene::LeaderboardSave) {
        scenes_.requestChange(make_unique<LeaderboardScene>(context, LeaderboardSaveRequest{Player::One, 4200}));
    } else if (options_.startScene == StartScene::Sprites) {
        scenes_.requestChange(make_unique<SpriteSheetScene>(context, options_.devPage));
    } else {
        scenes_.requestChange(make_unique<MenuScene>(context));
    }
    scenes_.applyPendingChange();
}

int Game::run() {
    uint64_t previousNs = SDL_GetTicksNS();
    double accumulator = 0.0;
    uint64_t frames = 0;

    while (!scenes_.quitRequested()) {
        const uint64_t nowNs = SDL_GetTicksNS();
        const double frameSeconds =
            min(static_cast<double>(nowNs - previousNs) / 1e9, kMaxFrameSeconds);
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
                if (Scene* scene = scenes_.current()) {
                    scene->handleEvent(event);
                }
            }
        }

        while (accumulator >= kStepSeconds) {
            if (Scene* scene = scenes_.current()) {
                scene->update(kStepSeconds);
            }
            accumulator -= kStepSeconds;
        }

        SDL_Renderer& renderer = sdl_.renderer();
        SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255);
        SDL_RenderClear(&renderer);
        if (Scene* scene = scenes_.current()) {
            scene->render(renderer);
        }
        if (options_.screenshotPath && options_.maxFrames && frames + 1 >= *options_.maxFrames) {
            saveScreenshot(renderer, *options_.screenshotPath);
        }
        SDL_RenderPresent(&renderer);

        scenes_.applyPendingChange();

        // Sin vsync el bucle giraría sin pausa; se limita a ~60 FPS.
        if (!sdl_.vsyncEnabled()) {
            const uint64_t elapsedNs = SDL_GetTicksNS() - nowNs;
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
