#include "core/combat/CombatResolution.h"

#include <algorithm>

namespace wf::core {

std::optional<Hit> findHit(const Fighter& attacker, const Fighter& defender) {
    if (!attacker.attackCanConnect() || !defender.canBeHit()) return std::nullopt;
    const std::optional<Rect> hitbox = attacker.hitbox();
    if (!hitbox || !overlaps(*hitbox, defender.hurtbox())) return std::nullopt;

    int direction = 0;
    if (defender.x() > attacker.x()) direction = 1;
    else if (defender.x() < attacker.x()) direction = -1;
    else direction = attacker.facingSign();
    return Hit{*attacker.attack(), direction};
}

void separateFighters(Fighter& a, Fighter& b) {
    const Rect pa = a.pushbox();
    const Rect pb = b.pushbox();
    if (!overlaps(pa, pb)) return;

    const double penetration = std::min(pa.right(), pb.right()) - std::max(pa.left, pb.left);
    // ¿Quién está a la izquierda? Los empates exactos dejan a `a` a la izquierda (solo alcanzable
    // al ubicar a ambos luchadores en la misma x a propósito).
    Fighter& left = a.x() <= b.x() ? a : b;
    Fighter& right = a.x() <= b.x() ? b : a;

    left.moveX(-penetration * 0.5);
    right.moveX(penetration * 0.5);

    // Una pared pudo absorber parte del empuje: el otro luchador cede para compensar el resto.
    if (overlaps(left.pushbox(), right.pushbox())) {
        right.moveX(left.pushbox().right() - right.pushbox().left);
        if (overlaps(left.pushbox(), right.pushbox())) {
            left.moveX(-(left.pushbox().right() - right.pushbox().left));
        }
    }
}

}  // namespace wf::core
