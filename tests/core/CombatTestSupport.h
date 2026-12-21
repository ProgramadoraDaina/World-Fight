#pragma once

// Utilidades compartidas de los tests de combate: paso fijo de 60 Hz, pads con guion, RNG determinista.

#include "core/combat/CombatConstants.h"
#include "core/combat/Fighter.h"
#include "core/combat/FighterInput.h"
#include "core/combat/Random.h"
#include "core/combat/Round.h"

#include "TestHarness.h"

#include <cmath>
#include <optional>
#include <utility>

namespace wf::test {

inline constexpr double kDt = 1.0 / 60.0;

inline bool near(double a, double b, double tolerance) { return std::fabs(a - b) <= tolerance; }

// Un control con guion: se define `held` y se llama a `read()` una vez por tick para obtener la
// entrada con flancos detectados.
struct Pad {
    core::HeldActions held;
    core::InputTracker tracker;

    core::FighterInput read() { return tracker.next(held); }
};

inline core::RandomSource constantRandom(double value) {
    return [value] { return value; };
}

// Avanza `ticks` veces a un luchador solo con el estado mantenido actual del pad.
inline void run(core::Fighter& fighter, Pad& pad, int ticks,
                std::optional<double> opponentX = std::nullopt) {
    for (int i = 0; i < ticks; ++i) fighter.update(kDt, pad.read(), opponentX);
}

// Presiona un botón durante exactamente un tick (flanco) y luego lo suelta.
inline void tapPunch(core::Fighter& fighter, Pad& pad) {
    pad.held.punch = true;
    run(fighter, pad, 1);
    pad.held.punch = false;
}

inline void tapKick(core::Fighter& fighter, Pad& pad) {
    pad.held.kick = true;
    run(fighter, pad, 1);
    pad.held.kick = false;
}

// Instantánea comparable de un luchador (sin temporizadores que avanzan solos, como el enfriamiento).
struct FighterSnapshot {
    double x = 0.0;
    double y = 0.0;
    double life = 0.0;
    core::FighterState state = core::FighterState::Idle;
    core::Facing facing = core::Facing::Right;
    std::optional<core::AttackKind> attack;
    core::AttackPhase phase = core::AttackPhase::None;
    bool hasHitbox = false;

    bool operator==(const FighterSnapshot&) const = default;
};

inline FighterSnapshot snapshot(const core::Fighter& f) {
    return {f.x(), f.y(), f.life(), f.state(), f.facing(), f.attack(), f.attackPhase(), f.hitbox().has_value()};
}

// Verifica que un luchador está en el estado posterior a un reinicio total. Recibe una copia: además
// de inspeccionar el estado, lo hace avanzar sin entradas (no debe haber empuje ni estado residual) y
// comprueba que puede lanzar un puñetazo de inmediato (no queda enfriamiento).
inline void checkFreshFighter(core::Fighter f, double x, core::Facing facing) {
    CHECK(f.state() == core::FighterState::Idle);
    CHECK(!f.attack().has_value());
    CHECK(f.attackPhase() == core::AttackPhase::None);
    CHECK(!f.hitbox().has_value());
    CHECK(!f.airborne());
    CHECK(near(f.x(), x, 1e-9));
    CHECK(near(f.y(), core::kGroundY, 1e-9));
    CHECK(f.facing() == facing);
    CHECK(near(f.life(), core::kMaxLife, 1e-9));
    CHECK(near(f.punchCooldownRemaining(), 0.0, 1e-9));
    CHECK(near(f.shockRemaining(), 0.0, 1e-9));
    CHECK(near(f.hitStunRemaining(), 0.0, 1e-9));
    CHECK(near(f.stateTime(), 0.0, 1e-9));

    Pad idle;
    run(f, idle, 30);
    CHECK(near(f.x(), x, 1e-9));
    CHECK(f.state() == core::FighterState::Idle);
    tapPunch(f, idle);
    CHECK(f.state() == core::FighterState::Punch);
}

// Una ronda de dos jugadores manejada por dos pads.
struct Sim {
    core::Round round;
    Pad pad1;
    Pad pad2;

    explicit Sim(core::CharacterId a = core::CharacterId::Ryu, core::CharacterId b = core::CharacterId::Ryu,
                 core::RandomSource random = constantRandom(0.99))
        : round(core::Matchup{a, b}, std::move(random)) {}

    void step() { round.update(kDt, pad1.read(), pad2.read()); }
    void run(int ticks) {
        for (int i = 0; i < ticks; ++i) step();
    }
    [[nodiscard]] const core::Fighter& p1() const { return round.fighter(core::Player::One); }
    [[nodiscard]] const core::Fighter& p2() const { return round.fighter(core::Player::Two); }
};

}  // namespace wf::test
