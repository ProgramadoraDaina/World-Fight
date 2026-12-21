#pragma once

namespace wf::core {

// Un botón lógico durante un tick: `held` = presionado ahora, `pressed` = se presionó en este tick.
struct Button {
    bool held = false;
    bool pressed = false;
};

// Entrada por tick de un luchador, ya mapeada a acciones (sin conocimiento de teclado/gamepad).
struct FighterInput {
    Button left;
    Button right;
    Button jump;
    Button crouch;
    Button punch;
    Button kick;

    [[nodiscard]] bool anyHeld() const {
        return left.held || right.held || jump.held || crouch.held || punch.held || kick.held;
    }
};

// Estado mantenido en bruto de las acciones, tal como lo reporta una capa de entrada.
struct HeldActions {
    bool left = false;
    bool right = false;
    bool jump = false;
    bool crouch = false;
    bool punch = false;
    bool kick = false;
};

// Convierte los estados mantenidos por tick en FighterInput detectando flancos de subida.
class InputTracker {
public:
    [[nodiscard]] FighterInput next(const HeldActions& now) {
        FighterInput in;
        in.left = {now.left, now.left && !previous_.left};
        in.right = {now.right, now.right && !previous_.right};
        in.jump = {now.jump, now.jump && !previous_.jump};
        in.crouch = {now.crouch, now.crouch && !previous_.crouch};
        in.punch = {now.punch, now.punch && !previous_.punch};
        in.kick = {now.kick, now.kick && !previous_.kick};
        previous_ = now;
        return in;
    }

private:
    HeldActions previous_;
};

}  // namespace wf::core
