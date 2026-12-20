#pragma once

#include "core/combat/Fighter.h"

#include <optional>

namespace wf::core {

// Un ataque conectado, decidido a partir del estado actual (previo al daño) de ambos luchadores.
struct Hit {
    AttackKind kind;
    int pushDirection;  // lado hacia el que se empuja al defensor: +1 derecha, -1 izquierda
};

// ¿La hitbox activa de `attacker` se solapa ahora con la hurtbox de `defender`? No modifica nada,
// así ambos luchadores se evalúan contra el mismo estado antes de aplicar cualquier daño.
[[nodiscard]] std::optional<Hit> findHit(const Fighter& attacker, const Fighter& defender);

// Evita que las dos pushboxes se solapen (y las mantiene dentro del escenario). Cada luchador cede
// la mitad de la penetración, así que ningún jugador se ve favorecido; contra una pared el otro
// cede todo. Las pushboxes solo se separan si también se solapan en vertical; el pico del salto
// es menor que el cuerpo, así que en la práctica un luchador que salta igual es empujado y nadie
// puede saltar sobre el otro.
void separateFighters(Fighter& a, Fighter& b);

}  // namespace wf::core
