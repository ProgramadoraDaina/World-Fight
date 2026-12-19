#include "ui/SelectorScene.h"

#include "infra/SdlContext.h"
#include "ui/Backdrop.h"
#include "ui/CharacterArt.h"
#include "ui/MenuScene.h"
#include "ui/PlaceholderScene.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>

namespace wf::ui {

namespace {

constexpr const char* kFont = "fonts/arcade.ttf";
constexpr float kScreenW = static_cast<float>(infra::SdlContext::kLogicalWidth);
constexpr float kScreenH = static_cast<float>(infra::SdlContext::kLogicalHeight);

// Same design space as the menu: legacy numbers in background-image pixels times uiScale.
constexpr float kLogoScale = 0.1859F;
constexpr float kLogoX = 20.0F;
constexpr float kLogoY = 10.0F;
constexpr float kFontSize = 15.0F;
constexpr float kStatusFontSize = 11.0F;
constexpr float kButtonX = 30.0F;
constexpr float kPlayY = 220.0F;
constexpr float kBackY = 260.0F;
constexpr float kButtonW = 200.0F;
constexpr float kButtonH = 30.0F;
constexpr float kStatusY1 = 300.0F;
constexpr float kStatusY2 = 320.0F;

// Portrait grid origin, as fractions of the screen (legacy seleccion.cpp:92-95).
constexpr float kColumnX[] = {0.47F, 0.65F};
constexpr float kRowY[] = {0.20F, 0.50F};

constexpr float kFrameThickness = 4.0F;

constexpr SDL_Color kWhite{255, 255, 255, 255};
constexpr SDL_Color kButton{212, 43, 43, 255};
constexpr SDL_Color kButtonDisabled{110, 60, 60, 255};
// Player colors. The legacy code documented P1 = red and P2 = blue but applied them swapped
// (seleccion.cpp:295-297); here the documented assignment is used everywhere.
constexpr SDL_Color kPlayer1{255, 0, 0, 200};
constexpr SDL_Color kPlayer2{3, 74, 252, 200};
// Brighter variants for text, readable on the dark background.
constexpr SDL_Color kPlayer1Text{255, 90, 90, 255};
constexpr SDL_Color kPlayer2Text{90, 150, 255, 255};

float textureWidth(SDL_Texture& texture) {
    float w = 0.0F;
    float h = 0.0F;
    SDL_GetTextureSize(&texture, &w, &h);
    return w;
}

bool contains(const SDL_FRect& r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

SDL_Color playerColor(core::Player player) {
    return player == core::Player::One ? kPlayer1 : kPlayer2;
}

struct SdlFreeDeleter {
    void operator()(void* p) const noexcept { SDL_free(p); }
};

// Gamepad 1 (first connected) controls P1, gamepad 2 controls P2; others are ignored.
std::optional<core::Player> playerForGamepad(SDL_JoystickID id) {
    int count = 0;
    std::unique_ptr<SDL_JoystickID[], SdlFreeDeleter> ids(SDL_GetGamepads(&count));
    if (!ids) {
        return std::nullopt;
    }
    for (int i = 0; i < std::min(count, 2); ++i) {
        if (ids[i] == id) {
            return i == 0 ? core::Player::One : core::Player::Two;
        }
    }
    return std::nullopt;
}

void drawFrame(SDL_Renderer& renderer, const SDL_FRect& rect, SDL_Color color, float gap) {
    SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, 255);
    for (float i = 0.0F; i < kFrameThickness; i += 1.0F) {
        const float grow = gap + i + 1.0F;
        const SDL_FRect r{rect.x - grow, rect.y - grow, rect.w + 2.0F * grow, rect.h + 2.0F * grow};
        SDL_RenderRect(&renderer, &r);
    }
}

}  // namespace

SelectorScene::SelectorScene(SceneContext context)
    : context_(context),
      background_(context.textures.get("Fondo degradado.png")),
      logo_(context.textures.get("world fight titulo del juego.png")),
      uiScale_(kScreenW / textureWidth(*background_)),
      play_{infra::TextLabel(context.fonts.get(kFont, kFontSize * uiScale_), "Jugar", kWhite), {}, 0.0F, 0.0F},
      back_{infra::TextLabel(context.fonts.get(kFont, kFontSize * uiScale_), "Volver", kWhite), {}, 0.0F, 0.0F},
      status1_(context.fonts.get(kFont, kStatusFontSize * uiScale_), "", kPlayer1Text),
      status2_(context.fonts.get(kFont, kStatusFontSize * uiScale_), "", kPlayer2Text) {
    const float s = uiScale_;

    float logoW = 0.0F;
    float logoH = 0.0F;
    SDL_GetTextureSize(logo_, &logoW, &logoH);
    logoRect_ = {kLogoX * s, kLogoY * s, logoW * kLogoScale * s, logoH * kLogoScale * s};

    const auto entries = core::roster();
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const core::CharacterId id = entries[i].id;
        const PortraitArt& art = portraitArt(id);
        const SDL_FRect source{static_cast<float>(art.cropX), static_cast<float>(art.cropY),
                               static_cast<float>(art.cropW), static_cast<float>(art.cropH)};
        const SDL_FRect rect{kScreenW * kColumnX[i % core::kRosterColumns],
                             kScreenH * kRowY[i / core::kRosterColumns], source.w * art.scaleX * s,
                             source.h * art.scaleY * s};
        portraits_.push_back(Portrait{id, context_.textures.get(art.texturePath), source, rect});
    }

    auto layoutButton = [s](Button& button, float y) {
        button.rect = {kButtonX * s, y * s, kButtonW * s, kButtonH * s};
        button.labelX = button.rect.x + (button.rect.w - static_cast<float>(button.label.width())) * 0.5F;
        button.labelY = button.rect.y + (button.rect.h - static_cast<float>(button.label.height())) * 0.5F;
    };
    layoutButton(play_, kPlayY);
    layoutButton(back_, kBackY);

    status1Pos_ = {kButtonX * s, kStatusY1 * s};
    status2Pos_ = {kButtonX * s, kStatusY2 * s};
    refreshStatus();
}

void SelectorScene::refreshStatus() {
    auto text = [this](core::Player player, const char* prefix) {
        const auto pick = selection_.pickOf(player);
        return std::string(prefix) + (pick ? std::string(core::characterInfo(*pick).displayName) : "-");
    };
    status1_.setText(text(core::Player::One, "Jugador 1: "));
    status2_.setText(text(core::Player::Two, "Jugador 2: "));
}

void SelectorScene::startFight() {
    const auto matchup = selection_.matchup();
    if (!matchup) {
        return;
    }
    // Combat is not ported yet: show the matchup on a placeholder.
    const std::string names = std::string(core::characterInfo(matchup->player1).displayName) + " vs " +
                              std::string(core::characterInfo(matchup->player2).displayName);
    context_.scenes.requestChange(std::make_unique<PlaceholderScene>(context_, "Combate", names));
}

void SelectorScene::goBack() {
    context_.scenes.requestChange(std::make_unique<MenuScene>(context_));
}

void SelectorScene::handleKey(SDL_Keycode key) {
    using core::Player;
    switch (key) {
        case SDLK_A: selection_.move(Player::One, -1, 0); break;
        case SDLK_D: selection_.move(Player::One, 1, 0); break;
        case SDLK_W: selection_.move(Player::One, 0, -1); break;
        case SDLK_S: selection_.move(Player::One, 0, 1); break;
        case SDLK_LEFT: selection_.move(Player::Two, -1, 0); break;
        case SDLK_RIGHT: selection_.move(Player::Two, 1, 0); break;
        case SDLK_UP: selection_.move(Player::Two, 0, -1); break;
        case SDLK_DOWN: selection_.move(Player::Two, 0, 1); break;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
        case SDLK_SPACE: startFight(); break;
        case SDLK_ESCAPE: goBack(); break;
        default: break;
    }
    refreshStatus();
}

void SelectorScene::handleMouse(const SDL_MouseButtonEvent& button) {
    const bool left = button.button == SDL_BUTTON_LEFT;
    const bool right = button.button == SDL_BUTTON_RIGHT;
    if (!left && !right) {
        return;
    }
    // Left click picks for P1, right click for P2 (legacy seleccion.cpp:220-290).
    for (const Portrait& portrait : portraits_) {
        if (contains(portrait.rect, button.x, button.y)) {
            selection_.pick(left ? core::Player::One : core::Player::Two, portrait.id);
            refreshStatus();
            return;
        }
    }
    if (left && contains(play_.rect, button.x, button.y)) {
        startFight();
    } else if (left && contains(back_.rect, button.x, button.y)) {
        goBack();
    }
}

void SelectorScene::handleGamepad(const SDL_GamepadButtonEvent& button) {
    if (button.button == SDL_GAMEPAD_BUTTON_EAST) {
        goBack();
        return;
    }
    const std::optional<core::Player> player = playerForGamepad(button.which);
    if (!player) {
        return;
    }
    switch (button.button) {
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: selection_.move(*player, -1, 0); break;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: selection_.move(*player, 1, 0); break;
        case SDL_GAMEPAD_BUTTON_DPAD_UP: selection_.move(*player, 0, -1); break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: selection_.move(*player, 0, 1); break;
        case SDL_GAMEPAD_BUTTON_SOUTH:
            // A picks the highlighted fighter; once the player has one, A starts the fight.
            if (!selection_.pickOf(*player)) {
                selection_.move(*player, 0, 0);
            } else {
                startFight();
            }
            break;
        default: break;
    }
    refreshStatus();
}

void SelectorScene::handleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
            if (!event.key.repeat) {
                handleKey(event.key.key);
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN: handleMouse(event.button); break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: handleGamepad(event.gbutton); break;
        default: break;
    }
}

void SelectorScene::update(double /*dt*/) {}

void SelectorScene::drawPortrait(SDL_Renderer& renderer, const Portrait& portrait) const {
    const bool p1 = selection_.pickOf(core::Player::One) == portrait.id;
    const bool p2 = selection_.pickOf(core::Player::Two) == portrait.id;

    // Tint like the legacy selector; a mirror pick blends both player colors.
    SDL_Color tint = kWhite;
    Uint8 alpha = 255;
    if (p1 || p2) {
        const SDL_Color a = p1 ? kPlayer1 : kPlayer2;
        const SDL_Color b = p2 ? kPlayer2 : kPlayer1;
        tint = {static_cast<Uint8>((a.r + b.r) / 2), static_cast<Uint8>((a.g + b.g) / 2),
                static_cast<Uint8>((a.b + b.b) / 2), 255};
        alpha = kPlayer1.a;
    }
    SDL_SetTextureColorMod(portrait.texture, tint.r, tint.g, tint.b);
    SDL_SetTextureAlphaMod(portrait.texture, alpha);
    SDL_RenderTexture(&renderer, portrait.texture, &portrait.source, &portrait.rect);
    // The texture is shared through the cache: restore it for other scenes.
    SDL_SetTextureColorMod(portrait.texture, 255, 255, 255);
    SDL_SetTextureAlphaMod(portrait.texture, 255);

    // Frames keep both players readable even when they pick the same fighter.
    if (p2) {
        drawFrame(renderer, portrait.rect, playerColor(core::Player::Two), 0.0F);
    }
    if (p1) {
        drawFrame(renderer, portrait.rect, playerColor(core::Player::One), p2 ? kFrameThickness : 0.0F);
    }
}

void SelectorScene::render(SDL_Renderer& renderer) {
    drawCoverBackdrop(renderer, *background_);
    SDL_RenderTexture(&renderer, logo_, nullptr, &logoRect_);

    for (const Portrait& portrait : portraits_) {
        drawPortrait(renderer, portrait);
    }

    status1_.draw(renderer, status1Pos_.x, status1Pos_.y);
    status2_.draw(renderer, status2Pos_.x, status2Pos_.y);

    const SDL_Color playColor = selection_.isReady() ? kButton : kButtonDisabled;
    SDL_SetRenderDrawColor(&renderer, playColor.r, playColor.g, playColor.b, 255);
    SDL_RenderFillRect(&renderer, &play_.rect);
    SDL_SetRenderDrawColor(&renderer, kButton.r, kButton.g, kButton.b, 255);
    SDL_RenderFillRect(&renderer, &back_.rect);
    play_.label.draw(renderer, play_.labelX, play_.labelY);
    back_.label.draw(renderer, back_.labelX, back_.labelY);
}

}  // namespace wf::ui
