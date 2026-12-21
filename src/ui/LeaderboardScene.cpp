#include "ui/LeaderboardScene.h"

#include "infra/SdlContext.h"
#include "ui/Backdrop.h"
#include "ui/MenuScene.h"

#include <algorithm>
#include <memory>
#include <span>
#include <string>

using namespace std;
using namespace wf::core;
using namespace wf::infra;

namespace wf::ui {

namespace {

constexpr const char* kFont = "fonts/arcade.ttf";
constexpr float kScreenW = static_cast<float>(SdlContext::kLogicalWidth);
constexpr float kScreenH = static_cast<float>(SdlContext::kLogicalHeight);

// Posiciones y tamaños del legado (Archivo.cpp). Allí todo se multiplicaba por uiScale (ancho del
// escritorio / ancho de la imagen de fondo) o se tomaba como fracción del ancho o alto de pantalla;
// con la pantalla lógica de 1280x720 eso equivale a los 2/3 del tamaño de 1920x1080.
constexpr float kLogoScale = 0.1859F;
constexpr float kLogoX = 20.0F;
constexpr float kLogoY = 10.0F;

constexpr float kBackX = 30.0F;
constexpr float kBackBottomMargin = 80.0F;  // desde el borde inferior de la pantalla
constexpr float kBackW = 230.0F;
constexpr float kBackH = 30.0F;
constexpr float kBackFont = 14.0F;

constexpr float kTitleFont = 18.0F;
constexpr float kTitle1X = 0.55F;  // fracción del ancho
constexpr float kTitle1Y = 20.0F;
constexpr float kTitle2X = 0.48F;
constexpr float kTitle2Y = 55.0F;

constexpr float kHeaderFont = 10.0F;
constexpr float kHeaderY = 80.0F;
constexpr float kNameColumnX = 0.45F;  // fracciones del ancho
constexpr float kPointsColumnX = 0.61F;
constexpr float kWinsColumnX = 0.75F;

constexpr float kNameFont = 22.0F;
constexpr float kNameX = 40.0F;
constexpr float kNameY = 192.0F;
constexpr float kPromptFont = 8.0F;
constexpr float kPromptX = 30.0F;
constexpr float kPromptY = 170.0F;
constexpr float kHintY = 220.0F;
// El legado dibujaba "N puntos" en y = 485 (fuera de la pantalla, tamaño 5): aquí va bajo el aviso.
constexpr float kPointsY = 245.0F;

constexpr float kStreakFont = 8.0F;
constexpr float kStreakY = 0.55F;  // fracción del alto
constexpr float kStreakGap = 12.0F;  // píxeles mínimos bajo la última fila

constexpr SDL_Color kWhite{255, 255, 255, 255};
constexpr SDL_Color kHintColor{255, 255, 255, 100};
constexpr SDL_Color kButtonColor{212, 43, 43, 255};
constexpr SDL_Color kErrorColor{255, 100, 100, 255};

bool contains(const SDL_FRect& r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

SDL_Window* findWindow() {
    if (SDL_Window* focused = SDL_GetKeyboardFocus()) {
        return focused;
    }
    int count = 0;
    SDL_Window** windows = SDL_GetWindows(&count);
    SDL_Window* first = (windows != nullptr && count > 0) ? windows[0] : nullptr;
    SDL_free(windows);
    return first;
}

}  // namespace

LeaderboardScene::LeaderboardScene(SceneContext context, optional<LeaderboardSaveRequest> request)
    : context_(context),
      request_(request),
      board_(context.leaderboards.load()),
      background_(context.textures.get("Fondo degradado.png")),
      logo_(context.textures.get("world fight titulo del juego.png")),
      uiScale_(kScreenW / [this] {
          float w = 0.0F;
          float h = 0.0F;
          SDL_GetTextureSize(background_, &w, &h);
          return w;
      }()),
      back_(context.fonts.get(kFont, kBackFont * uiScale_), "Volver al menu", kWhite),
      title1_(context.fonts.get(kFont, kTitleFont * uiScale_), "Tabla de", kWhite),
      title2_(context.fonts.get(kFont, kTitleFont * uiScale_), "Clasificacion", kWhite),
      headerName_(context.fonts.get(kFont, kHeaderFont * uiScale_), "NOMBRES", kWhite),
      headerPoints_(context.fonts.get(kFont, kHeaderFont * uiScale_), "PUNTOS", kWhite),
      headerWins_(context.fonts.get(kFont, kHeaderFont * uiScale_), "VICTORIAS", kWhite),
      nameLabel_(context.fonts.get(kFont, kNameFont * uiScale_), "", kWhite),
      prompt_(context.fonts.get(kFont, kPromptFont * uiScale_), "Escribe el nombre del ganador", kWhite),
      hint_(context.fonts.get(kFont, kPromptFont * uiScale_), "Presiona ENTER para guardar", kHintColor),
      pointsLabel_(context.fonts.get(kFont, kPromptFont * uiScale_), "", kWhite),
      streak_(context.fonts.get(kFont, kStreakFont * uiScale_),
              "Racha actual: P1 " + to_string(context.streaks.current(Player::One)) + " / P2 " +
                  to_string(context.streaks.current(Player::Two)),
              kWhite) {
    float logoW = 0.0F;
    float logoH = 0.0F;
    SDL_GetTextureSize(logo_, &logoW, &logoH);
    logoRect_ = {kLogoX * uiScale_, kLogoY * uiScale_, logoW * kLogoScale * uiScale_,
                 logoH * kLogoScale * uiScale_};

    backRect_ = {kBackX * uiScale_, kScreenH - kBackBottomMargin * uiScale_, kBackW * uiScale_,
                 kBackH * uiScale_};
    backLabelX_ = backRect_.x + (backRect_.w - static_cast<float>(back_.width())) * 0.5F;
    backLabelY_ = backRect_.y + (backRect_.h - static_cast<float>(back_.height())) * 0.5F;

    rowsTop_ = kHeaderY * uiScale_ + static_cast<float>(headerName_.height());
    rowStep_ = static_cast<float>(headerName_.height());
    rebuildRows();

    if (request_) {
        pointsLabel_.setText(to_string(request_->points) + " puntos");
        startTextInput();
    }
}

LeaderboardScene::~LeaderboardScene() {
    stopTextInput();
}

void LeaderboardScene::startTextInput() {
    SDL_Window* window = findWindow();
    if (window == nullptr) {
        SDL_Log("No se pudo iniciar la entrada de texto: no hay ventana (%s)", SDL_GetError());
        return;
    }
    if (!SDL_StartTextInput(window)) {
        SDL_Log("No se pudo iniciar la entrada de texto: %s", SDL_GetError());
        return;
    }
    textInputActive_ = true;
}

void LeaderboardScene::stopTextInput() {
    if (!textInputActive_) {
        return;
    }
    if (SDL_Window* window = findWindow()) {
        SDL_StopTextInput(window);
    }
    textInputActive_ = false;
}

// Se arman las etiquetas una sola vez por cambio del ranking (no por cuadro).
void LeaderboardScene::rebuildRows() {
    rows_.clear();
    TTF_Font& font = context_.fonts.get(kFont, kHeaderFont * uiScale_);
    for (const LeaderboardEntry& entry : board_.top(kLeaderboardRows)) {
        rows_.push_back(Row{TextLabel(font, entry.name, kWhite), TextLabel(font, to_string(entry.points), kWhite),
                            TextLabel(font, to_string(entry.wins), kWhite)});
    }
    // La racha va en y = 0.55 H como en el legado, salvo que la tabla llegue hasta ahí.
    const float tableBottom = rowsTop_ + rowStep_ * static_cast<float>(rows_.size());
    streakY_ = max(kStreakY * kScreenH, tableBottom + kStreakGap);
}

void LeaderboardScene::refreshNameLabels() {
    nameLabel_.setText(editor_.text());
    // Al editar se descarta un aviso de error previo.
    hint_.setText("Presiona ENTER para guardar");
    hint_.setColor(kHintColor);
}

void LeaderboardScene::trySave() {
    if (!editing() || !editor_.valid()) {
        return;
    }
    // Se registra sobre una copia: si el guardado falla, el ranking en memoria queda intacto y al
    // reintentar no se suman los puntos dos veces.
    Leaderboard updated = board_;
    if (!updated.record(editor_.trimmed(), request_->points)) {
        return;
    }
    if (!context_.leaderboards.save(updated)) {
        hint_.setText("No se pudo guardar. Enter para reintentar");
        hint_.setColor(kErrorColor);
        return;
    }
    board_ = move(updated);
    saved_ = true;
    stopTextInput();
    rebuildRows();
    hint_.setText("Puntaje guardado");
    hint_.setColor(kWhite);
}

void LeaderboardScene::goBack() {
    context_.scenes.requestChange(make_unique<MenuScene>(context_));
}

void LeaderboardScene::handleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_TEXT_INPUT:
            // Se ignora mientras siga apretada alguna tecla del combate (ver update()).
            if (editing() && acceptText_ && editor_.insert(event.text.text)) {
                refreshNameLabels();
            }
            break;
        case SDL_EVENT_KEY_DOWN:
            switch (event.key.key) {
                case SDLK_ESCAPE:
                    goBack();
                    break;
                case SDLK_BACKSPACE:
                    if (editing() && editor_.erase()) {
                        refreshNameLabels();
                    }
                    break;
                case SDLK_RETURN:
                case SDLK_KP_ENTER:
                    if (event.key.repeat) {
                        break;
                    }
                    if (editing()) {
                        trySave();
                    } else {
                        goBack();
                    }
                    break;
                default:
                    break;
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event.button.button == SDL_BUTTON_LEFT && contains(backRect_, event.button.x, event.button.y)) {
                goBack();
            }
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (event.gbutton.button == SDL_GAMEPAD_BUTTON_EAST ||
                (event.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH && !editing())) {
                goBack();
            }
            break;
        default:
            break;
    }
}

void LeaderboardScene::update(double /*dt*/) {
    // La entrada de texto arranca en el constructor: una tecla que sigue apretada desde el combate
    // (y su repetición automática) generaría SDL_EVENT_TEXT_INPUT y se colaría en el nombre. Por eso
    // se acepta texto recién cuando no queda ninguna tecla apretada; con un solo tick no alcanzaría,
    // porque la repetición sigue mientras la tecla esté abajo.
    if (!acceptText_) {
        int count = 0;
        const bool* keys = SDL_GetKeyboardState(&count);
        acceptText_ = keys == nullptr || ranges::none_of(span<const bool>(keys, static_cast<size_t>(count)),
                                                       [](bool down) { return down; });
    }
}

void LeaderboardScene::render(SDL_Renderer& renderer) {
    drawCoverBackdrop(renderer, *background_);
    SDL_RenderTexture(&renderer, logo_, nullptr, &logoRect_);

    SDL_SetRenderDrawColor(&renderer, kButtonColor.r, kButtonColor.g, kButtonColor.b, kButtonColor.a);
    SDL_RenderFillRect(&renderer, &backRect_);
    back_.draw(renderer, backLabelX_, backLabelY_);

    title1_.draw(renderer, kScreenW * kTitle1X, kTitle1Y * uiScale_);
    title2_.draw(renderer, kScreenW * kTitle2X, kTitle2Y * uiScale_);

    if (request_) {
        nameLabel_.draw(renderer, kNameX * uiScale_, kNameY * uiScale_);
        prompt_.draw(renderer, kPromptX * uiScale_, kPromptY * uiScale_);
        if (saved_ || !editor_.text().empty()) {
            hint_.draw(renderer, kPromptX * uiScale_, kHintY * uiScale_);
        }
        pointsLabel_.draw(renderer, kPromptX * uiScale_, kPointsY * uiScale_);
    }

    const float headerY = kHeaderY * uiScale_;
    headerName_.draw(renderer, kScreenW * kNameColumnX, headerY);
    headerPoints_.draw(renderer, kScreenW * kPointsColumnX, headerY);
    headerWins_.draw(renderer, kScreenW * kWinsColumnX, headerY);
    float y = rowsTop_;
    for (Row& row : rows_) {
        row.name.draw(renderer, kScreenW * kNameColumnX, y);
        row.points.draw(renderer, kScreenW * kPointsColumnX, y);
        row.wins.draw(renderer, kScreenW * kWinsColumnX, y);
        y += rowStep_;
    }

    streak_.draw(renderer, kScreenW * kNameColumnX, streakY_);
}

}  // namespace wf::ui
