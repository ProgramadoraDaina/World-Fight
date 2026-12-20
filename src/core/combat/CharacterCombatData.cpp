#include "core/combat/CharacterCombatData.h"

namespace wf::core {

namespace {

// Entradas del legado (ParametroSprites.cpp:16-45, tamaños de cuadro leídos de assets/).
// El legado ubica cada caja en una fracción de los límites globales del sprite actual:
//   centerX = bounds.left + bounds.width * ratioX   (sprite mira a la IZQUIERDA, espejado a la derecha)
//   centerY = bounds.top  + bounds.height * ratioY
// con bounds.width = frameWidth * scaleX y bounds.height = frameHeight * 1.1, centrado en la x
// del luchador (origen = mitad del ancho del cuadro). Todos los cuadros de un personaje tienen el
// mismo tamaño, así que la caja legada es constante por personaje. La convertimos a "relativa a
// los pies" (pies = base de la hurtbox, que es donde el legado ajusta el suelo) y escalamos con
// kLegacyToLogical.
struct LegacyParams {
    double frameWidth;
    double frameHeight;
    double scaleX;
    double hurtWidth, hurtHeight, hurtRatioX, hurtRatioY;
    double hitWidth, hitHeight, hitRatioX, hitRatioY;
};

constexpr double kLegacyScaleY = 1.1;

struct DerivedBoxes {
    BoxSpec hurtbox;
    BoxSpec hitbox;
    BoxSpec sprite;
    double pushWidth;
    double pushHeight;
};

constexpr DerivedBoxes derive(const LegacyParams& p) {
    const double spriteWidth = p.frameWidth * p.scaleX;
    const double spriteHeight = p.frameHeight * kLegacyScaleY;
    const double hurtCenterY = spriteHeight * p.hurtRatioY;  // desde la parte superior del sprite
    const double feetY = hurtCenterY + p.hurtHeight * 0.5;   // base de la hurtbox, desde la parte superior
    const double hitCenterY = spriteHeight * p.hitRatioY;
    const double k = kLegacyToLogical;
    DerivedBoxes d{};
    d.hurtbox = {spriteWidth * (0.5 - p.hurtRatioX) * k, (hurtCenterY - feetY) * k, p.hurtWidth * k,
                 p.hurtHeight * k};
    d.hitbox = {spriteWidth * (0.5 - p.hitRatioX) * k, (hitCenterY - feetY) * k, p.hitWidth * k,
                p.hitHeight * k};
    // Cuadro del sprite: centrado en x; su borde superior está a feetY por encima de los pies.
    d.sprite = {0.0, (spriteHeight * 0.5 - feetY) * k, spriteWidth * k, spriteHeight * k};
    d.pushWidth = p.hurtWidth * k;
    d.pushHeight = p.hurtHeight * k;
    return d;
}

// Tamaños de cuadro: Ryu 396x414, Joseph 483x378, Moon 384x360, Camila 576x381 (no se considera
// el arte recortado por alfa, igual que el legado, que usaba los límites completos de la textura).
constexpr DerivedBoxes kRyuBoxes = derive({396, 414, 1.0, 180, 350, 0.54, 0.57, 150, 135, 0.33, 0.33});
constexpr DerivedBoxes kJosephBoxes = derive({483, 378, 1.0, 200, 390, 0.62, 0.48, 175, 125, 0.30, 0.40});
constexpr DerivedBoxes kCamilaBoxes = derive({576, 381, 0.8, 210, 330, 0.63, 0.49, 175, 125, 0.30, 0.30});
constexpr DerivedBoxes kMoonBoxes = derive({384, 360, 1.0, 160, 320, 0.50, 0.50, 150, 150, 0.20, 0.35});

// Cuadros activos: aquellos donde la extremidad está más adelantada, medido como cuánto se extiende
// la silueta opaca de cada cuadro de ataque más allá de la silueta en reposo, del lado al que mira
// (los sprites miran a la izquierda). La cantidad de cuadros viene de RutasSprites.cpp.
// TODO(visual-check): confirmar a ojo los cuadros activos cuando el slice de sprites los renderice.
constexpr CharacterCombatData make(const DerivedBoxes& b, AttackTiming punch, AttackTiming kick) {
    return {b.hurtbox, b.hitbox, b.sprite, b.pushWidth, b.pushHeight, punch, kick};
}

//                                                  cuadros, primero, último
constexpr CharacterCombatData kRyu = make(kRyuBoxes, {5, 2, 3}, {5, 3, 4});
constexpr CharacterCombatData kJoseph = make(kJosephBoxes, {11, 5, 6}, {5, 2, 2});
constexpr CharacterCombatData kCamila = make(kCamilaBoxes, {7, 2, 2}, {6, 3, 3});
// El puñetazo de Moon es un ping-pong de 5 PNG (1,2,3,4,5,4,3,1) = 8 cuadros; activo en la ida.
constexpr CharacterCombatData kMoon = make(kMoonBoxes, {8, 2, 3}, {6, 3, 3});

}  // namespace

const CharacterCombatData& combatData(CharacterId id) {
    switch (id) {
        case CharacterId::Ryu: return kRyu;
        case CharacterId::Joseph: return kJoseph;
        case CharacterId::Camila: return kCamila;
        case CharacterId::Moon: return kMoon;
    }
    return kRyu;
}

}  // namespace wf::core
