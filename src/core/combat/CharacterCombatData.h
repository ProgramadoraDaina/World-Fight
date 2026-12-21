#pragma once

#include "core/Roster.h"
#include "core/combat/CombatConstants.h"
#include "core/combat/Geometry.h"

namespace wf::core {

enum class AttackKind { Punch, Kick };

// Caja relativa a la posición de los pies del luchador, en píxeles lógicos.
// `forward` es el desplazamiento horizontal del centro de la caja hacia donde mira.
// `centerY` es el desplazamiento vertical del centro de la caja desde los pies (negativo = arriba).
struct BoxSpec {
    double forward = 0.0;
    double centerY = 0.0;
    double width = 0.0;
    double height = 0.0;
};

// Línea de tiempo del ataque en cuadros de animación (kAnimationFrameSeconds cada uno).
// startup = cuadros antes de activeFirst, active = activeFirst..activeLast, recovery = el resto.
struct AttackTiming {
    int frames = 0;
    int activeFirst = 0;
    int activeLast = 0;

    [[nodiscard]] constexpr double duration() const { return frames * kAnimationFrameSeconds; }
    [[nodiscard]] constexpr double activeStart() const { return activeFirst * kAnimationFrameSeconds; }
    [[nodiscard]] constexpr double activeEnd() const { return (activeLast + 1) * kAnimationFrameSeconds; }
};

struct CharacterCombatData {
    BoxSpec hurtbox;     // donde se puede golpear al luchador
    BoxSpec hitbox;      // donde golpea un ataque activo (misma caja para puño y patada, como en legado)
    // Rectángulo donde se dibuja el cuadro del sprite, relativo a los pies, con `forward` = 0 (el
    // sprite se centra en x). Es la fuente única de la geometría del sprite: la hurtbox y la hitbox
    // se derivan del mismo dato, así que ajustar los números legados en un solo lugar mueve todo.
    BoxSpec sprite;
    double pushWidth;    // ancho del cuerpo para que los luchadores no se solapen (centrado en x)
    double pushHeight;
    AttackTiming punch;
    AttackTiming kick;

    [[nodiscard]] const AttackTiming& timing(AttackKind kind) const {
        return kind == AttackKind::Punch ? punch : kick;
    }
};

[[nodiscard]] const CharacterCombatData& combatData(CharacterId id);

// Rectángulo en el mundo de una caja para un luchador en (x, feetY) mirando hacia `facingSign`
// (+1 derecha, -1 izquierda).
[[nodiscard]] constexpr Rect worldRect(const BoxSpec& box, double x, double feetY, int facingSign) {
    const double cx = x + box.forward * facingSign;
    return {cx - box.width * 0.5, feetY + box.centerY - box.height * 0.5, box.width, box.height};
}

}  // namespace wf::core
