#pragma once

#include "core/CharacterSelection.h"
#include "core/Leaderboard.h"
#include "core/NameEditor.h"
#include "infra/TextLabel.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

#include <optional>
#include <vector>

namespace wf::ui {

// Pedido de guardado: el ganador de un combate escribe su nombre para sumar sus puntos al ranking.
struct LeaderboardSaveRequest {
    core::Player winner;
    int points;
};

// Tabla de clasificación (top 10) con dos modos:
//   - guardado (con `request`): el ganador escribe su nombre (máx. 8 caracteres) y Enter guarda;
//     BACKSPACE borra; ESC, el botón o el gamepad B vuelven al menú sin guardar.
//   - consulta (sin `request`, desde el menú principal): solo muestra la tabla.
// Debajo de la tabla se muestra la racha actual de cada lugar (solo de la sesión).
// El ranking se lee del disco una vez al abrir la escena y se escribe solo al guardar.
class LeaderboardScene final : public Scene {
public:
    explicit LeaderboardScene(SceneContext context, std::optional<LeaderboardSaveRequest> request = std::nullopt);
    ~LeaderboardScene() override;

    LeaderboardScene(const LeaderboardScene&) = delete;
    LeaderboardScene& operator=(const LeaderboardScene&) = delete;

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    struct Row {
        infra::TextLabel name;
        infra::TextLabel points;
        infra::TextLabel wins;
    };

    [[nodiscard]] bool editing() const { return request_ && !saved_; }
    void rebuildRows();
    void refreshNameLabels();
    void trySave();
    void goBack();
    void startTextInput();
    void stopTextInput();

    SceneContext context_;
    std::optional<LeaderboardSaveRequest> request_;
    core::Leaderboard board_;
    core::NameEditor editor_;
    bool saved_ = false;
    bool acceptText_ = false;  // true cuando ya no quedan teclas apretadas del combate
    bool textInputActive_ = false;

    SDL_Texture* background_;
    SDL_Texture* logo_;
    SDL_FRect logoRect_{};
    SDL_FRect backRect_{};
    float backLabelX_ = 0.0F;
    float backLabelY_ = 0.0F;
    float uiScale_;

    infra::TextLabel back_;
    infra::TextLabel title1_;
    infra::TextLabel title2_;
    infra::TextLabel headerName_;
    infra::TextLabel headerPoints_;
    infra::TextLabel headerWins_;
    infra::TextLabel nameLabel_;
    infra::TextLabel prompt_;
    infra::TextLabel hint_;
    infra::TextLabel pointsLabel_;
    infra::TextLabel streak_;
    std::vector<Row> rows_;
    float rowsTop_ = 0.0F;
    float rowStep_ = 0.0F;
    float streakY_ = 0.0F;
};

}  // namespace wf::ui
