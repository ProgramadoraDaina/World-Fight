#include "ui/FighterAnimations.h"

#include "core/combat/CharacterCombatData.h"
#include "core/combat/CombatConstants.h"

#include <algorithm>
#include <initializer_list>
#include <utility>

using namespace std;
using namespace wf::core;

namespace wf::ui {

namespace {

// Construye rutas "<dir><prefijo><n>.png" para cada número dado, en el orden dado (con repetidos).
vector<string> seq(const string& dir, const string& prefix, initializer_list<int> numbers) {
    vector<string> paths;
    for (const int n : numbers) {
        paths.push_back(dir + prefix + to_string(n) + ".png");
    }
    return paths;
}

// Números consecutivos first..last.
vector<string> range(const string& dir, const string& prefix, int first, int last) {
    vector<string> paths;
    for (int n = first; n <= last; ++n) {
        paths.push_back(dir + prefix + to_string(n) + ".png");
    }
    return paths;
}

vector<string> join(vector<string> a, const vector<string>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

void setClip(FighterArt& art, Clip clip, vector<string> paths) {
    art.frames[static_cast<size_t>(clip)] = move(paths);
}

// Las listas reproducen RutasSprites.cpp tal cual, incluidos los cuadros repetidos y los de CAYENDO
// que se toman prestados de la carpeta de muerte. Aquí solo va el tamaño del recorte de textura; la
// escala y la posición del sprite y de las cajas vienen de core/combat/CharacterCombatData.cpp.

FighterArt makeRyu() {
    FighterArt art;
    art.frameWidth = 396;
    art.frameHeight = 414;
    setClip(art, Clip::Idle, range("SpriteR/Quieto/", "SpriteRQuieto", 1, 7));
    setClip(art, Clip::Jump, range("SpriteR/Salto/", "SpriteRSalto", 1, 1));
    setClip(art, Clip::Kick, range("SpriteR/Patada/", "SpriteRPatada", 1, 5));
    setClip(art, Clip::Punch, range("SpriteR/Ataque Punio/", "SpriteRGolpe", 1, 5));
    setClip(art, Clip::Fall,
        join(range("SpriteR/Cayendo/", "SpriteRCayendo", 1, 2),
             seq("SpriteR/Muerte/", "SpriteRMuerte", {4, 6})));
    setClip(art, Clip::Crouch, range("SpriteR/Agachado/", "SpriteRAgachado", 1, 1));
    setClip(art, Clip::Walk, range("SpriteR/Caminando/", "SpriteRCaminando", 1, 8));
    setClip(art, Clip::Hit, range("SpriteR/Golpeado/", "SpriteRGolpeado", 1, 4));
    setClip(art, Clip::Victory, seq("SpriteR/Celebracion/", "SpriteRCelebracion", {1, 2, 3, 4, 3, 4, 2}));
    setClip(art, Clip::Death, range("SpriteR/Muerte/", "SpriteRMuerte", 1, 9));
    setClip(art, Clip::Shock, range("SpriteR/Shokeado/", "SpriteRShokeado", 1, 6));
    return art;
}

FighterArt makeJoseph() {
    FighterArt art;
    art.frameWidth = 483;
    art.frameHeight = 378;
    setClip(art, Clip::Idle, range("SpriteJ/Quieto/", "SpriteJQuieto", 1, 7));
    setClip(art, Clip::Jump, range("SpriteJ/Salto/", "SpriteJSalto", 1, 1));
    setClip(art, Clip::Kick, range("SpriteJ/Patada/", "SpriteJPatada", 1, 5));
    setClip(art, Clip::Punch, range("SpriteJ/Golpe Punio/", "SpriteJGolpe", 1, 11));
    setClip(art, Clip::Fall, range("SpriteJ/Cayendo/", "SpriteJCaida", 1, 2));
    setClip(art, Clip::Crouch, range("SpriteJ/Agachado/", "SpriteJAgachado", 1, 1));
    setClip(art, Clip::Walk, range("SpriteJ/Corre/", "SpriteJCorre", 1, 12));
    setClip(art, Clip::Hit, range("SpriteJ/Golpeado/", "SpriteJGolpeado", 1, 3));
    setClip(art, Clip::Victory,
        seq("SpriteJ/Celebracion/", "SpriteJCelebracion", {1, 2, 3, 4, 5, 6, 7, 3, 2, 1}));
    setClip(art, Clip::Death, range("SpriteJ/Muerte/", "SpriteJMuerte", 1, 6));
    setClip(art, Clip::Shock, range("SpriteJ/Shokeado/", "SpriteJShokeado", 1, 1));
    return art;
}

FighterArt makeMoon() {
    FighterArt art;
    art.frameWidth = 384;
    art.frameHeight = 360;
    setClip(art, Clip::Idle, range("SpriteM/Quieto/", "SpriteMQuieto", 1, 1));
    setClip(art, Clip::Jump, range("SpriteM/Salto/", "SpriteMSalto", 1, 1));
    setClip(art, Clip::Kick, range("SpriteM/Patada/", "SpriteMPatada", 1, 6));
    setClip(art, Clip::Punch, seq("SpriteM/Ataque Punio/", "SpriteMGolpe", {1, 2, 3, 4, 5, 4, 3, 1}));
    setClip(art, Clip::Fall, range("SpriteM/Cayendo/", "SpriteMCayendo", 1, 8));
    setClip(art, Clip::Crouch, range("SpriteM/Agachado/", "SpriteMAgachado", 1, 1));
    setClip(art, Clip::Walk, range("SpriteM/Run/", "SpriteMRun", 1, 6));
    setClip(art, Clip::Hit, range("SpriteM/Golpeado/", "SpriteMGolpeado", 1, 3));
    setClip(art, Clip::Victory,
        seq("SpriteM/Celebracion/", "SpriteMCelebracion", {1, 2, 2, 3, 3, 2, 2, 1}));
    setClip(art, Clip::Death, range("SpriteM/Muerte/", "SpriteMMuerto", 1, 4));
    setClip(art, Clip::Shock, range("SpriteM/Shokeado/", "SpriteMShokeado", 1, 2));
    return art;
}

FighterArt makeCamila() {
    FighterArt art;
    art.frameWidth = 576;
    art.frameHeight = 381;
    // Los cuadros de reposo están en la raíz de la carpeta, sin subcarpeta.
    setClip(art, Clip::Idle, range("SpriteC/", "SpriteC", 1, 7));
    setClip(art, Clip::Jump, range("SpriteC/Salto/", "SpriteCSalto", 1, 1));
    setClip(art, Clip::Kick, range("SpriteC/Patada/", "SpriteCPatada", 1, 6));
    setClip(art, Clip::Punch, range("SpriteC/Golpe Punio/", "SpriteCPunio", 1, 7));
    setClip(art, Clip::Fall,
        join(range("SpriteC/Cayendo/", "SpriteCCaida", 1, 5),
             seq("SpriteC/Muerte/", "SpriteCMuerte", {7, 8})));
    setClip(art, Clip::Crouch, range("SpriteC/Agachado/", "SpriteCAgachado", 1, 1));
    setClip(art, Clip::Walk, range("SpriteC/Caminando/", "SpriteCCamina", 1, 12));
    setClip(art, Clip::Hit, range("SpriteC/Golpeado/", "SpriteCGolpeado", 1, 2));
    setClip(art, Clip::Victory,
        seq("SpriteC/Celebracion/", "SpriteCCelebrando",
            {1, 2, 3, 4, 5, 6, 7, 8, 9, 9, 10, 11, 12, 12, 7, 6, 5}));
    setClip(art, Clip::Death, range("SpriteC/Muerte/", "SpriteCMuerte", 1, 9));
    setClip(art, Clip::Shock, range("SpriteC/Shokeado/", "SpriteCShokeado", 1, 4));
    return art;
}

int loopIndex(int frame, size_t count) {
    return count == 0 ? 0 : frame % static_cast<int>(count);
}

int clampIndex(int frame, size_t count) {
    return clamp(frame, 0, max(0, static_cast<int>(count) - 1));
}

// Índice de una animación de KO (un solo recorrido, kKnockoutFrameSeconds por cuadro).
int knockoutIndex(double stateTime, size_t count) {
    return clampIndex(static_cast<int>((stateTime + kTimeEpsilon) / kKnockoutFrameSeconds), count);
}

}  // namespace

const FighterArt& fighterArt(CharacterId id) {
    static const FighterArt kRyu = makeRyu();
    static const FighterArt kJoseph = makeJoseph();
    static const FighterArt kCamila = makeCamila();
    static const FighterArt kMoon = makeMoon();
    switch (id) {
        case CharacterId::Ryu: return kRyu;
        case CharacterId::Joseph: return kJoseph;
        case CharacterId::Camila: return kCamila;
        case CharacterId::Moon: return kMoon;
    }
    return kRyu;
}

SpriteRect spriteRect(CharacterId id, double x, double feetY) {
    const Rect rect = worldRect(combatData(id).sprite, x, feetY, 1);
    return {rect.left, rect.top, rect.width, rect.height};
}

double deathDuration(const FighterArt& art) {
    return static_cast<double>(art.clip(Clip::Death).size()) * kKnockoutFrameSeconds;
}

double knockoutDuration(const FighterArt& art, bool knockoutDecidesMatch) {
    const Clip clip = knockoutDecidesMatch ? Clip::Death : Clip::Fall;
    return static_cast<double>(art.clip(clip).size()) * kKnockoutFrameSeconds;
}

bool knockoutFinished(const Fighter& fighter, bool knockoutDecidesMatch) {
    if (!fighter.isKnockedOut()) return true;
    return fighter.stateTime() + kTimeEpsilon >=
           knockoutDuration(fighterArt(fighter.character()), knockoutDecidesMatch);
}

SpriteFrame selectFrame(const FighterArt& art, const PoseInput& pose) {
    auto looping = [&](Clip clip, int frame) {
        return SpriteFrame{clip, loopIndex(frame, art.clip(clip).size())};
    };
    switch (pose.state) {
        case FighterState::Idle: return looping(Clip::Idle, pose.animationFrame);
        case FighterState::Walk: return looping(Clip::Walk, pose.animationFrame);
        case FighterState::Jump: return looping(Clip::Jump, pose.animationFrame);
        case FighterState::Crouch: return looping(Clip::Crouch, pose.animationFrame);
        case FighterState::Shock: return looping(Clip::Shock, pose.animationFrame);
        case FighterState::Punch:
            return {Clip::Punch, clampIndex(pose.animationFrame, art.clip(Clip::Punch).size())};
        case FighterState::Kick:
            return {Clip::Kick, clampIndex(pose.animationFrame, art.clip(Clip::Kick).size())};
        case FighterState::HitStun:
            return {Clip::Hit, clampIndex(pose.hitFrame, art.clip(Clip::Hit).size())};
        case FighterState::Knockout: {
            const Clip clip = pose.knockoutDecidesMatch ? Clip::Death : Clip::Fall;
            return {clip, knockoutIndex(pose.stateTime, art.clip(clip).size())};
        }
        case FighterState::Victory:
            if (!pose.celebrating) return looping(Clip::Idle, pose.animationFrame);
            return looping(Clip::Victory, static_cast<int>((pose.celebrateTime + kTimeEpsilon) / kAnimationFrameSeconds));
    }
    return {};
}

FighterPresentation::FighterPresentation(CharacterId id, RandomSource random)
    : art_(fighterArt(id)), random_(move(random)) {}

void FighterPresentation::update(double dt, const Fighter& self, const Fighter& opponent,
                                 bool matchDecidedByKnockOut) {
    // Un golpe nuevo: entramos a HitStun, o su temporizador se reinició (otro golpe durante el aturdimiento).
    if (self.state() == FighterState::HitStun) {
        const bool freshHit = previousState_ != FighterState::HitStun || self.stateTime() <= previousStateTime_;
        if (freshHit) {
            const size_t count = art_.clip(Clip::Hit).size();
            hitFrame_ = clampIndex(static_cast<int>(random_() * static_cast<double>(count)), count);
        }
    }
    previousState_ = self.state();
    previousStateTime_ = self.stateTime();

    // El legado solo celebra cuando el rival terminó su animación de muerte; core ya marca la victoria.
    if (self.state() == FighterState::Victory) {
        const bool opponentDone = matchDecidedByKnockOut && opponent.state() == FighterState::Knockout &&
                                  opponent.stateTime() + kTimeEpsilon >= deathDuration(fighterArt(opponent.character()));
        if (opponentDone) {
            celebrateTime_ = celebrating_ ? celebrateTime_ + dt : 0.0;
            celebrating_ = true;
        } else {
            celebrating_ = false;
            celebrateTime_ = 0.0;
        }
    } else {
        celebrating_ = false;
        celebrateTime_ = 0.0;
    }

    PoseInput pose;
    pose.state = self.state();
    pose.stateTime = self.stateTime();
    pose.animationFrame = self.animationFrame();
    pose.knockoutDecidesMatch = matchDecidedByKnockOut;
    pose.hitFrame = hitFrame_;
    pose.celebrating = celebrating_;
    pose.celebrateTime = celebrateTime_;
    frame_ = selectFrame(art_, pose);
}

}  // namespace wf::ui
