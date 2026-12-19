#include "app/Game.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <charconv>
#include <cstdint>
#include <cstring>
#include <exception>
#include <string_view>
#include <system_error>

int main(int argc, char* argv[]) {
    wf::app::GameOptions options;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke-frames") == 0) {
            const std::string_view text = (i + 1 < argc) ? argv[++i] : std::string_view{};
            std::uint64_t frames = 0;
            const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), frames);
            if (text.empty() || ec != std::errc{} || end != text.data() + text.size() || frames == 0) {
                SDL_Log("Invalid --smoke-frames value (expected an integer > 0)");
                return 1;
            }
            options.maxFrames = frames;
        } else if (std::strcmp(argv[i], "--screenshot") == 0) {
            if (i + 1 >= argc) {
                SDL_Log("--screenshot needs a file path");
                return 1;
            }
            options.screenshotPath = argv[++i];
        } else if (std::strcmp(argv[i], "--start-scene") == 0) {
            const std::string_view name = (i + 1 < argc) ? argv[++i] : std::string_view{};
            if (name == "menu") {
                options.startScene = wf::app::StartScene::Menu;
            } else if (name == "instructions") {
                options.startScene = wf::app::StartScene::Instructions;
            } else if (name == "selector") {
                options.startScene = wf::app::StartScene::Selector;
            } else {
                SDL_Log("--start-scene expects 'menu', 'instructions' or 'selector'");
                return 1;
            }
        }
    }
    if (options.screenshotPath && !options.maxFrames) {
        SDL_Log("--screenshot requires --smoke-frames");
        return 1;
    }

    try {
        wf::app::Game game(options);
        return game.run();
    } catch (const std::exception& e) {
        SDL_Log("Fatal error: %s", e.what());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "World Fight", e.what(), nullptr);
        return 1;
    }
}
