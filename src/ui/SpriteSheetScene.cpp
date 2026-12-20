#include "ui/SpriteSheetScene.h"

#include "core/combat/CharacterCombatData.h"
#include "core/combat/CombatConstants.h"
#include "infra/SdlContext.h"
#include "ui/MenuScene.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

using namespace std;
using namespace wf::core;
using namespace wf::infra;

namespace wf::ui {

namespace {

constexpr const char* kFont = "fonts/arcade.ttf";
constexpr float kScreenW = static_cast<float>(SdlContext::kLogicalWidth);
constexpr float kScreenH = static_cast<float>(SdlContext::kLogicalHeight);
constexpr float kHeaderH = 62.0F;
constexpr float kSectionH = 22.0F;
constexpr float kMargin = 8.0F;

constexpr SDL_Color kWhite{255, 255, 255, 255};
constexpr SDL_Color kGrey{150, 150, 160, 255};

// Rectángulo de una caja relativa a los pies, escalado y con los pies en (centerX, feetY).
SDL_FRect scaledBox(const BoxSpec& box, float centerX, float feetY, float scale) {
    const Rect r = worldRect(box, 0.0, 0.0, 1);  // el sprite se dibuja mirando a la derecha
    return {centerX + static_cast<float>(r.left) * scale, feetY + static_cast<float>(r.top) * scale,
            static_cast<float>(r.width) * scale, static_cast<float>(r.height) * scale};
}

void drawThick(SDL_Renderer& renderer, const SDL_FRect& rect, int thickness) {
    for (int i = 0; i < thickness; ++i) {
        const float g = static_cast<float>(i);
        const SDL_FRect r{rect.x + g, rect.y + g, rect.w - 2.0F * g, rect.h - 2.0F * g};
        SDL_RenderRect(&renderer, &r);
    }
}

}  // namespace

SpriteSheetScene::SpriteSheetScene(SceneContext context, int page) : context_(context) {
    const auto entries = roster();
    sprites_.reserve(entries.size());
    for (const CharacterInfo& entry : entries) {
        sprites_.emplace_back(context.textures, entry.id, [] { return 0.0; });
    }
    loadPage(page);
}

void SpriteSheetScene::loadPage(int page) {
    const auto entries = roster();
    const int count = static_cast<int>(entries.size());
    page_ = ((page % count) + count) % count;
    character_ = entries[static_cast<size_t>(page_)].id;

    const FighterArt& art = fighterArt(character_);
    const CharacterCombatData& data = combatData(character_);
    const double spriteW = data.sprite.width;
    const double spriteH = data.sprite.height;
    const double feetFromTop = -spriteRect(character_, 0.0, 0.0).y;

    struct Section {
        Clip clip;
        const AttackTiming* timing;
        const char* name;
    };
    const Section sections[] = {{Clip::Punch, &data.punch, "Punch"}, {Clip::Kick, &data.kick, "Kick"}};
    const int punchFrames = static_cast<int>(art.clip(Clip::Punch).size());
    const int kickFrames = static_cast<int>(art.clip(Clip::Kick).size());

    // Elige cuántos cuadros por línea da la escala mayor que aún cabe en pantalla.
    const double availableH = kScreenH - kHeaderH - 2.0 * kSectionH - kMargin;
    double bestScale = 0.0;
    int perLine = 1;
    for (int n = 1; n <= max(punchFrames, kickFrames); ++n) {
        const int lines = (punchFrames + n - 1) / n + (kickFrames + n - 1) / n;
        const double s = min({1.0, kScreenW / n / spriteW, availableH / lines / spriteH});
        if (s > bestScale) {
            bestScale = s;
            perLine = n;
        }
    }
    scale_ = static_cast<float>(bestScale);
    const float cellW = kScreenW / static_cast<float>(perLine);
    const float cellH = static_cast<float>(spriteH * bestScale);

    TTF_Font& small = context_.fonts.get(kFont, 14.0F);
    TTF_Font& tiny = context_.fonts.get(kFont, 12.0F);
    headings_.clear();
    headings_.emplace_back(small,
                           string(characterInfo(character_).displayName) + "  (" + to_string(page_ + 1) + "/" +
                               to_string(count) + ")  LEFT/RIGHT: character   ESC: menu",
                           kWhite);
    headings_.emplace_back(tiny,
                           "cyan = core hurtbox, red = core hitbox, green cell = core ACTIVE frames (index from 0)",
                           kGrey);

    sections_.clear();
    cells_.clear();
    float y = kHeaderH;
    for (const Section& section : sections) {
        const auto& paths = art.clip(section.clip);
        const int frames = static_cast<int>(paths.size());
        sections_.push_back(SectionLabel{
            TextLabel(small,
                      string(section.name) + ": " + to_string(frames) + " frames, active " +
                          to_string(section.timing->activeFirst) + ".." + to_string(section.timing->activeLast),
                      kWhite),
            y});
        y += kSectionH;
        for (int i = 0; i < frames; ++i) {
            const float col = static_cast<float>(i % perLine);
            const float line = static_cast<float>(i / perLine);
            const SDL_FRect box{col * cellW, y + line * cellH, cellW, cellH};
            const bool active = i >= section.timing->activeFirst && i <= section.timing->activeLast;
            cells_.push_back(Cell{SpriteFrame{section.clip, i}, active, box, box.x + cellW * 0.5F,
                                  box.y + static_cast<float>(feetFromTop * bestScale),
                                  TextLabel(tiny, to_string(i), active ? SDL_Color{80, 255, 80, 255} : kWhite)});
        }
        y += static_cast<float>((frames + perLine - 1) / perLine) * cellH;
    }
}

void SpriteSheetScene::handleEvent(const SDL_Event& event) {
    if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat) {
        return;
    }
    switch (event.key.key) {
        case SDLK_ESCAPE: context_.scenes.requestChange(make_unique<MenuScene>(context_)); break;
        case SDLK_LEFT:
        case SDLK_A: loadPage(page_ - 1); break;
        case SDLK_RIGHT:
        case SDLK_D: loadPage(page_ + 1); break;
        default: break;
    }
}

void SpriteSheetScene::update(double /*dt*/) {}

void SpriteSheetScene::render(SDL_Renderer& renderer) {
    SDL_SetRenderDrawColor(&renderer, 24, 24, 30, 255);
    SDL_RenderFillRect(&renderer, nullptr);

    headings_[0].draw(renderer, kMargin, 8.0F);
    headings_[1].draw(renderer, kMargin, 34.0F);
    for (SectionLabel& section : sections_) {
        section.label.draw(renderer, kMargin, section.y + 2.0F);
    }

    const CharacterCombatData& data = combatData(character_);
    const FighterSprite& sprite = sprites_[static_cast<size_t>(page_)];
    for (Cell& cell : cells_) {
        if (cell.active) {
            SDL_SetRenderDrawColor(&renderer, 60, 200, 60, 255);
            drawThick(renderer, cell.box, 3);
        } else {
            SDL_SetRenderDrawColor(&renderer, 60, 60, 70, 255);
            SDL_RenderRect(&renderer, &cell.box);
        }

        sprite.drawFrame(renderer, cell.frame, cell.centerX, cell.feetY, Facing::Right, scale_);

        SDL_SetRenderDrawColor(&renderer, 0, 200, 255, 255);
        const SDL_FRect hurt = scaledBox(combatData(character_).hurtbox, cell.centerX, cell.feetY, scale_);
        SDL_RenderRect(&renderer, &hurt);

        if (cell.active) {
            SDL_SetRenderDrawColor(&renderer, 255, 40, 40, 255);
        } else {
            SDL_SetRenderDrawColor(&renderer, 110, 50, 50, 255);
        }
        const SDL_FRect hit = scaledBox(data.hitbox, cell.centerX, cell.feetY, scale_);
        SDL_RenderRect(&renderer, &hit);

        cell.label.draw(renderer, cell.box.x + 4.0F, cell.box.y + 2.0F);
    }
}

}  // namespace wf::ui
