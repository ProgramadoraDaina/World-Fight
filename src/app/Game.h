#pragma once

#include "app/SceneManager.h"
#include "infra/AssetRoot.h"
#include "infra/FontCache.h"
#include "core/WinStreaks.h"
#include "infra/GamepadManager.h"
#include "infra/LeaderboardStore.h"
#include "infra/SdlContext.h"
#include "infra/TextureCache.h"
#include "ui/StageLayout.h"

#include <cstdint>
#include <optional>
#include <string>

namespace wf::app {

// Combat (Ryu vs Moon) y Sprites (hoja de sprites) son solo para desarrollo.
// Leaderboard abre el ranking en modo consulta; LeaderboardSave, en modo guardado con un ganador ficticio.
enum class StartScene { Menu, Instructions, Selector, Combat, Sprites, Leaderboard, LeaderboardSave };

struct GameOptions {
    // Solo desarrollo: escena mostrada al iniciar (--start-scene).
    StartScene startScene = StartScene::Menu;
    // Solo desarrollo: página de la escena de sprites, índice del personaje (--dev-page).
    int devPage = 0;
    // Solo desarrollo: fuerza el escenario de CombatScene (--stage dojo|bamboo). Por defecto se sortea.
    std::optional<ui::StageId> forcedStage;
    // Si se define, el juego termina tras esta cantidad de cuadros renderizados (smoke tests).
    std::optional<std::uint64_t> maxFrames;
    // Solo desarrollo: con maxFrames, guarda el último cuadro como BMP antes de salir.
    std::optional<std::string> screenshotPath;
};

class Game {
public:
    explicit Game(GameOptions options = {});

    // Se ejecuta hasta que se pide salir. Devuelve el código de salida del proceso.
    int run();

private:
    static constexpr double kStepSeconds = 1.0 / 60.0;
    static constexpr std::uint64_t kFrameCapNs = 1000000000ULL / 60;
    static constexpr double kMaxFrameSeconds = 0.25;  // evita la espiral de la muerte

    GameOptions options_;
    infra::SdlContext sdl_;  // debe inicializarse antes de resolver los assets (SDL_GetBasePath)
    infra::TextureCache textures_;
    infra::FontCache fonts_;
    infra::GamepadManager gamepads_;
    infra::LeaderboardStore leaderboardStore_;  // antes que scenes_: las escenas lo usan al destruirse
    core::WinStreaks streaks_;
    SceneManager scenes_;
};

}  // namespace wf::app
