#include "core/combat/Fighter.h"

#include <algorithm>
#include <cmath>

namespace wf::core {

namespace {

// Verdadero cuando un temporizador acumulado alcanzó su objetivo (tolera el error de acumulación float).
bool reached(double elapsed, double target) { return elapsed + kTimeEpsilon >= target; }

}  // namespace

Fighter::Fighter(CharacterId id) : id_(id), data_(&combatData(id)) {}

void Fighter::reset(double x, Facing facing) {
    state_ = FighterState::Idle;
    stateTime_ = 0.0;
    x_ = x;
    y_ = kGroundY;
    velocityY_ = 0.0;
    airborne_ = false;
    facing_ = facing;
    life_ = kMaxLife;
    punchCooldown_ = 0.0;
    attackConnected_ = false;
    pushDirection_ = 0;
    pushDistance_ = 0.0;
    pushSeconds_ = 0.0;
    pushElapsed_ = 0.0;
    clampToStage();
}

int Fighter::animationFrame() const {
    return static_cast<int>((stateTime_ + kTimeEpsilon) / kAnimationFrameSeconds);
}

bool Fighter::isAttacking() const {
    return state_ == FighterState::Punch || state_ == FighterState::Kick;
}

std::optional<AttackKind> Fighter::attack() const {
    if (state_ == FighterState::Punch) return AttackKind::Punch;
    if (state_ == FighterState::Kick) return AttackKind::Kick;
    return std::nullopt;
}

AttackPhase Fighter::attackPhase() const {
    const auto kind = attack();
    if (!kind) return AttackPhase::None;
    const AttackTiming& timing = data_->timing(*kind);
    if (!reached(stateTime_, timing.activeStart())) return AttackPhase::Startup;
    if (!reached(stateTime_, timing.activeEnd())) return AttackPhase::Active;
    return AttackPhase::Recovery;
}

double Fighter::shockRemaining() const {
    return state_ == FighterState::Shock ? std::max(0.0, kShockSeconds - stateTime_) : 0.0;
}

double Fighter::hitStunRemaining() const {
    return state_ == FighterState::HitStun ? std::max(0.0, kHitStunSeconds - stateTime_) : 0.0;
}

Rect Fighter::hurtbox() const { return worldRect(data_->hurtbox, x_, y_, facingSign()); }

Rect Fighter::pushbox() const {
    return {x_ - data_->pushWidth * 0.5, y_ - data_->pushHeight, data_->pushWidth, data_->pushHeight};
}

std::optional<Rect> Fighter::hitbox() const {
    if (attackPhase() != AttackPhase::Active) return std::nullopt;
    return worldRect(data_->hitbox, x_, y_, facingSign());
}

bool Fighter::canBeHit() const {
    return state_ != FighterState::Crouch && state_ != FighterState::Knockout &&
           state_ != FighterState::Victory;
}

bool Fighter::attackCanConnect() const {
    return attackPhase() == AttackPhase::Active && !attackConnected_;
}

void Fighter::enter(FighterState next) {
    if (state_ == next) return;
    state_ = next;
    stateTime_ = 0.0;
}

void Fighter::applyGravity(double dt) {
    if (!airborne_) return;
    // Primero la posición, luego la velocidad: mismo orden de integración que el código legado por tick.
    y_ += velocityY_ * dt;
    velocityY_ += kGravity * dt;
    if (y_ >= kGroundY) {
        y_ = kGroundY;
        velocityY_ = 0.0;
        airborne_ = false;
    }
}

void Fighter::startPush(int direction, double distance, double seconds) {
    pushDirection_ = direction;
    pushDistance_ = distance;
    pushSeconds_ = seconds;
    pushElapsed_ = 0.0;
}

// La velocidad decae linealmente hasta cero durante `pushSeconds_`; la integral de todo el empuje es
// exactamente `pushDistance_`, independiente de dt.
void Fighter::applyPush(double dt) {
    if (pushDirection_ == 0 || pushElapsed_ >= pushSeconds_) return;
    const double t0 = pushElapsed_;
    const double t1 = std::min(t0 + dt, pushSeconds_);
    const double v0 = 2.0 * pushDistance_ / pushSeconds_;
    const auto travelled = [&](double t) { return v0 * (t - t * t / (2.0 * pushSeconds_)); };
    x_ += pushDirection_ * (travelled(t1) - travelled(t0));
    pushElapsed_ = t1;
}

void Fighter::clampToStage() {
    const double half = data_->pushWidth * 0.5;
    x_ = std::clamp(x_, half, kStageWidth - half);
}

void Fighter::moveX(double dx) {
    x_ += dx;
    clampToStage();
}

void Fighter::celebrate() {
    if (state_ == FighterState::Knockout) return;
    enter(FighterState::Victory);
    pushDirection_ = 0;
}

void Fighter::leaveStunOrShock() {
    pushDirection_ = 0;
    enter(airborne_ ? FighterState::Jump : FighterState::Idle);
}

void Fighter::startAttack(AttackKind kind) {
    enter(kind == AttackKind::Punch ? FighterState::Punch : FighterState::Kick);
    stateTime_ = 0.0;
    attackConnected_ = false;
    if (kind == AttackKind::Punch) punchCooldown_ = kPunchCooldownSeconds;
}

void Fighter::update(double dt, const FighterInput& input, std::optional<double> opponentX) {
    stateTime_ += dt;
    punchCooldown_ = std::max(0.0, punchCooldown_ - dt);

    switch (state_) {
        case FighterState::Knockout:
            applyPush(dt);
            applyGravity(dt);
            clampToStage();
            return;
        case FighterState::Victory:
            applyGravity(dt);
            clampToStage();
            return;
        case FighterState::HitStun:
            // Diseño del legado (se mantiene a propósito): cualquier acción mantenida cancela el
            // aturdimiento al instante.
            if (input.anyHeld() || reached(stateTime_, kHitStunSeconds)) {
                leaveStunOrShock();
                break;
            }
            applyPush(dt);
            applyGravity(dt);  // bug del legado corregido: la gravedad sigue actuando con el aturdimiento
            clampToStage();
            return;
        case FighterState::Shock:
            if (reached(stateTime_, kShockSeconds)) {
                leaveStunOrShock();
                break;
            }
            applyGravity(dt);
            clampToStage();
            return;
        default:
            break;
    }

    updateGround(dt, input, opponentX);
}

void Fighter::updateGround(double dt, const FighterInput& input, std::optional<double> opponentX) {
    // 1. Un ataque que completó su animación termina. Las pulsaciones hechas durante ella se ignoraron.
    if (const auto kind = attack(); kind && reached(stateTime_, data_->timing(*kind).duration())) {
        enter(airborne_ ? FighterState::Jump : FighterState::Idle);
    }

    const int dir = input.left.held ? -1 : (input.right.held ? 1 : 0);

    // 2. Salto (mantenido, como en el legado), solo cuando no ataca.
    if (!isAttacking() && !airborne_ && input.jump.held) {
        velocityY_ = -kJumpSpeed;
        airborne_ = true;
    }

    // 3. Iniciar un ataque: solo cuando no hay otro en curso (sin buffer de pulsaciones previas),
    //    y nunca agachado. El puño tiene prioridad si ambos se pulsan en el mismo tick.
    const bool crouching = !airborne_ && dir == 0 && input.crouch.held;
    if (!isAttacking() && !crouching) {
        if (input.punch.pressed && punchCooldown_ <= kTimeEpsilon) {
            startAttack(AttackKind::Punch);
        } else if (input.kick.pressed) {
            startAttack(AttackKind::Kick);
        }
    }
    const bool attacking = isAttacking();

    // 4. Movimiento horizontal. La orientación solo cambia con una dirección (sin auto-orientación) y
    //    se bloquea durante un ataque para que la hitbox no se pueda dirigir a mitad del golpe.
    if (dir != 0 && !attacking) facing_ = dir > 0 ? Facing::Right : Facing::Left;
    const bool canMove = !attacking || airborne_;
    if (dir != 0 && canMove) {
        bool allowed = true;
        if (opponentX && std::abs(x_ - *opponentX) >= kMaxFighterDistance) {
            // Demasiado lejos: solo se permiten movimientos hacia el oponente.
            allowed = (dir < 0 && x_ > *opponentX) || (dir > 0 && x_ < *opponentX);
        }
        if (allowed) x_ += dir * kWalkSpeed * dt;
    }

    // 5. Gravedad.
    applyGravity(dt);

    // 6. Estado de locomoción, derivado de lo que realmente ocurrió en este tick.
    if (!attacking) {
        if (airborne_) {
            enter(FighterState::Jump);
        } else if (dir != 0) {
            enter(FighterState::Walk);
        } else if (input.crouch.held) {
            enter(FighterState::Crouch);
        } else {
            enter(FighterState::Idle);
        }
    }
    clampToStage();
}

HitResult Fighter::receiveHit(AttackKind kind, int pushDirection, const RandomSource& rng) {
    const bool punch = kind == AttackKind::Punch;
    HitResult result;
    result.damage = punch ? kPunchDamage : kKickDamage;
    life_ = std::max(0.0, life_ - result.damage);
    facing_ = pushDirection > 0 ? Facing::Left : Facing::Right;  // girar hacia el atacante

    if (life_ <= 0.0) {
        enter(FighterState::Knockout);
        stateTime_ = 0.0;
        startPush(pushDirection, kKnockoutPushDistance, kKnockoutPushSeconds);
        result.knockedOut = true;
        return result;
    }

    const bool wasShocked = state_ == FighterState::Shock;
    if (life_ <= kShockLifeThreshold && rng() < kShockChance) {
        enter(FighterState::Shock);
        stateTime_ = 0.0;  // un nuevo shock reinicia el temporizador
        pushDirection_ = 0;
        result.shocked = true;
    } else if (!wasShocked) {
        // Recibir un golpe cancela el ataque en curso (sin congelar ni reanudar) y reinicia el
        // aturdimiento.
        enter(FighterState::HitStun);
        stateTime_ = 0.0;
        startPush(pushDirection, punch ? kPunchKnockbackDistance : kKickKnockbackDistance,
                  kKnockbackSeconds);
    }
    return result;
}

}  // namespace wf::core
