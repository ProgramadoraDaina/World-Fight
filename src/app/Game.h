#pragma once

#include "app/SceneManager.h"
#include "infra/AssetRoot.h"
#include "infra/FontCache.h"
#include "infra/GamepadManager.h"
#include "infra/SdlContext.h"
#include "infra/TextureCache.h"

#include <cstdint>
#include <optional>
#include <string>

namespace wf::app {

enum class StartScene { Menu, Instructions, Selector };

struct GameOptions {
    // Dev only: scene shown at startup (--start-scene).
    StartScene startScene = StartScene::Menu;
    // When set, the game exits after this many rendered frames (automated smoke tests).
    std::optional<std::uint64_t> maxFrames;
    // Dev only: with maxFrames, saves the last rendered frame as a BMP before exiting.
    std::optional<std::string> screenshotPath;
};

class Game {
public:
    explicit Game(GameOptions options = {});

    // Runs until quit is requested. Returns the process exit code.
    int run();

private:
    static constexpr double kStepSeconds = 1.0 / 60.0;
    static constexpr std::uint64_t kFrameCapNs = 1000000000ULL / 60;
    static constexpr double kMaxFrameSeconds = 0.25;  // avoids the spiral of death

    GameOptions options_;
    infra::SdlContext sdl_;  // must be initialised before resolving assets (SDL_GetBasePath)
    infra::TextureCache textures_;
    infra::FontCache fonts_;
    infra::GamepadManager gamepads_;
    SceneManager scenes_;
};

}  // namespace wf::app
