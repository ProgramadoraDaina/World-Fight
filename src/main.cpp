#include "app/Game.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <charconv>
#include <cstdint>
#include <cstring>
#include <exception>
#include <string_view>
#include <system_error>

using namespace std;
using namespace wf::app;
using namespace wf::ui;

int main(int argc, char* argv[]) {
    GameOptions options;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--smoke-frames") == 0) {
            const string_view text = (i + 1 < argc) ? argv[++i] : string_view{};
            uint64_t frames = 0;
            const auto [end, ec] = from_chars(text.data(), text.data() + text.size(), frames);
            if (text.empty() || ec != errc{} || end != text.data() + text.size() || frames == 0) {
                SDL_Log("Invalid --smoke-frames value (expected an integer > 0)");
                return 1;
            }
            options.maxFrames = frames;
        } else if (strcmp(argv[i], "--screenshot") == 0) {
            if (i + 1 >= argc) {
                SDL_Log("--screenshot needs a file path");
                return 1;
            }
            options.screenshotPath = argv[++i];
        } else if (strcmp(argv[i], "--start-scene") == 0) {
            const string_view name = (i + 1 < argc) ? argv[++i] : string_view{};
            if (name == "menu") {
                options.startScene = StartScene::Menu;
            } else if (name == "instructions") {
                options.startScene = StartScene::Instructions;
            } else if (name == "selector") {
                options.startScene = StartScene::Selector;
            } else if (name == "combat") {
                options.startScene = StartScene::Combat;
            } else if (name == "sprites") {
                options.startScene = StartScene::Sprites;
            } else if (name == "leaderboard") {
                options.startScene = StartScene::Leaderboard;
            } else if (name == "leaderboard-save") {
                options.startScene = StartScene::LeaderboardSave;
            } else {
                SDL_Log("--start-scene expects 'menu', 'instructions', 'selector', 'combat', 'sprites', "
                        "'leaderboard' or 'leaderboard-save'");
                return 1;
            }
        } else if (strcmp(argv[i], "--stage") == 0) {
            const string_view name = (i + 1 < argc) ? argv[++i] : string_view{};
            if (name == "dojo") {
                options.forcedStage = StageId::Dojo;
            } else if (name == "bamboo") {
                options.forcedStage = StageId::Bamboo;
            } else {
                SDL_Log("--stage expects 'dojo' or 'bamboo'");
                return 1;
            }
        } else if (strcmp(argv[i], "--dev-page") == 0) {
            const string_view text = (i + 1 < argc) ? argv[++i] : string_view{};
            int page = 0;
            const auto [end, ec] = from_chars(text.data(), text.data() + text.size(), page);
            if (text.empty() || ec != errc{} || end != text.data() + text.size() || page < 0) {
                SDL_Log("Invalid --dev-page value (expected an integer >= 0)");
                return 1;
            }
            options.devPage = page;
        }
    }
    if (options.screenshotPath && !options.maxFrames) {
        SDL_Log("--screenshot requires --smoke-frames");
        return 1;
    }

    try {
        Game game(options);
        return game.run();
    } catch (const exception& e) {
        SDL_Log("Fatal error: %s", e.what());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "World Fight", e.what(), nullptr);
        return 1;
    }
}
