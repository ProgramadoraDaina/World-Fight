#pragma once

#include "core/Roster.h"
#include "core/combat/CharacterCombatData.h"
#include "core/combat/FighterInput.h"
#include "core/combat/Geometry.h"
#include "core/combat/Random.h"

#include <optional>

namespace wf::core {

enum class FighterState {
    Idle,
    Walk,
    Jump,      // en el aire con control (también tras un ataque que termina en el aire)
    Crouch,    // inmune a puños y patadas
    Punch,
    Kick,
    HitStun,   // congelado durante kHitStunSeconds; se cancela con cualquier acción mantenida
    Shock,     // no puede actuar durante kShockSeconds
    Knockout,  // la vida llegó a 0: es empujado y luego queda en el suelo
    Victory,
};

enum class Facing { Left = -1, Right = 1 };

enum class AttackPhase { None, Startup, Active, Recovery };

struct HitResult {
    double damage = 0.0;
    bool knockedOut = false;
    bool shocked = false;
};

// Máquina de estados y física de un luchador. No sabe nada del oponente salvo una posición x
// opcional usada para la distancia máxima de caminata. El combate entre luchadores lo resuelve Round.
// La posición (x, y) es el punto de los pies; y crece hacia abajo y kGroundY es el suelo.
class Fighter {
public:
    explicit Fighter(CharacterId id);

    // Reinicio total: vida máxima, en el suelo, inactivo, temporizadores y enfriamientos a cero.
    void reset(double x, Facing facing);

    // Avanza un tick. `opponentX` (posición previa al tick) impide alejarse más allá de
    // kMaxFighterDistance.
    void update(double dt, const FighterInput& input, std::optional<double> opponentX = std::nullopt);

    // ---- Estado de solo lectura (para ui y reglas) ----
    [[nodiscard]] CharacterId character() const { return id_; }
    [[nodiscard]] FighterState state() const { return state_; }
    // Segundos en el estado actual; cuadro de animación = floor(stateTime / kAnimationFrameSeconds).
    [[nodiscard]] double stateTime() const { return stateTime_; }
    [[nodiscard]] int animationFrame() const;
    [[nodiscard]] double x() const { return x_; }
    [[nodiscard]] double y() const { return y_; }
    [[nodiscard]] double heightAboveGround() const { return kGroundY - y_; }
    [[nodiscard]] Facing facing() const { return facing_; }
    [[nodiscard]] int facingSign() const { return static_cast<int>(facing_); }
    [[nodiscard]] double life() const { return life_; }
    [[nodiscard]] bool airborne() const { return airborne_; }
    [[nodiscard]] bool isKnockedOut() const { return state_ == FighterState::Knockout; }
    [[nodiscard]] std::optional<AttackKind> attack() const;
    [[nodiscard]] AttackPhase attackPhase() const;
    [[nodiscard]] double punchCooldownRemaining() const { return punchCooldown_; }
    [[nodiscard]] double shockRemaining() const;
    [[nodiscard]] double hitStunRemaining() const;
    [[nodiscard]] Rect hurtbox() const;
    [[nodiscard]] Rect pushbox() const;
    // La caja de ataque, presente solo durante la fase activa de un ataque.
    [[nodiscard]] std::optional<Rect> hitbox() const;

    // ---- API de resolución de combate (usada por Round) ----
    // Los luchadores agachados, noqueados o victoriosos no pueden ser golpeados.
    [[nodiscard]] bool canBeHit() const;
    // Verdadero mientras un ataque está en su fase activa y aún no conectó.
    [[nodiscard]] bool attackCanConnect() const;
    void registerAttackConnected() { attackConnected_ = true; }
    // `pushDirection` es +1/-1: el lado hacia el que se empuja al luchador (lejos del atacante).
    HitResult receiveHit(AttackKind kind, int pushDirection, const RandomSource& rng);
    // Desplaza al luchador en horizontal (separación de pushboxes); se mantiene dentro del escenario.
    void moveX(double dx);
    // Pose de victoria. Sin efecto sobre un luchador noqueado.
    void celebrate();

private:
    void updateGround(double dt, const FighterInput& input, std::optional<double> opponentX);
    void startAttack(AttackKind kind);
    void enter(FighterState next);
    void applyGravity(double dt);
    void applyPush(double dt);
    void clampToStage();
    void startPush(int direction, double distance, double seconds);
    void leaveStunOrShock();
    [[nodiscard]] bool isAttacking() const;

    CharacterId id_;
    const CharacterCombatData* data_;

    FighterState state_ = FighterState::Idle;
    double stateTime_ = 0.0;
    double x_ = 0.0;
    double y_ = kGroundY;
    double velocityY_ = 0.0;
    bool airborne_ = false;
    Facing facing_ = Facing::Right;
    double life_ = kMaxLife;
    double punchCooldown_ = 0.0;
    bool attackConnected_ = false;

    // Empuje horizontal decreciente (retroceso por golpe y caída por KO).
    int pushDirection_ = 0;
    double pushDistance_ = 0.0;
    double pushSeconds_ = 0.0;
    double pushElapsed_ = 0.0;
};

}  // namespace wf::core
