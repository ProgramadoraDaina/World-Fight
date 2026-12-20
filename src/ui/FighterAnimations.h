#pragma once

#include "core/Roster.h"
#include "core/combat/Fighter.h"
#include "core/combat/Random.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

// Lógica de animación de los luchadores SIN SDL: tablas de cuadros por personaje, selección del
// cuadro a dibujar y estado de presentación (pose de golpe, retraso de la victoria). Al no incluir
// SDL se puede probar en tests/ui. Dibujar es trabajo de ui/FighterSprite.

namespace wf::ui {

// Lista de cuadros del legado (los nombres siguen a los estados de MaquinaDeEstados).
enum class Clip {
    Idle,     // QUIETO
    Walk,     // CORRIENDO
    Jump,     // SALTO
    Crouch,   // AGACHADO
    Punch,    // ATACAR_PUNIO
    Kick,     // ATACAR_PATADA
    Hit,      // GOLPEADO (se muestra un cuadro al azar durante todo el aturdimiento)
    Shock,    // SHOKEADO
    Death,    // MUERTE (KO que decide el combate)
    Fall,     // CAYENDO (KO de una ronda que no decide el combate)
    Victory,  // CELEBRANDO
};
inline constexpr std::size_t kClipCount = 11;

// Duración de un cuadro de las animaciones de KO. El legado la declaraba en 0.1 s pero en la práctica
// mostraba 20 ticks (1/3 s) por cuadro.
inline constexpr double kKnockoutFrameSeconds = 1.0 / 3.0;

// Todo lo que ui necesita saber del arte de un personaje.
struct FighterArt {
    // Tamaño del recorte de textura. Todos los cuadros se dibujan con un recorte de este tamaño
    // (ver Camila/Muerte/SpriteCMuerte2.png, más ancho). Dónde y cuán grande se dibuja el sprite
    // lo decide core (CharacterCombatData::sprite).
    int frameWidth = 0;
    int frameHeight = 0;
    // Rutas relativas a la raíz de assets, indexadas por Clip. Se repiten cuadros a propósito
    // (listas ping-pong), igual que en RutasSprites.cpp.
    std::array<std::vector<std::string>, kClipCount> frames;

    [[nodiscard]] const std::vector<std::string>& clip(Clip clip) const {
        return frames[static_cast<std::size_t>(clip)];
    }
};

[[nodiscard]] const FighterArt& fighterArt(core::CharacterId id);

// Rectángulo de dibujo (píxeles lógicos del escenario) de un sprite sin espejar. El sprite se centra
// horizontalmente en `x`, y su altura se fija para que la base de la hurtbox quede en `feetY`.
// Viene de core::CharacterCombatData::sprite.
struct SpriteRect {
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;
};
[[nodiscard]] SpriteRect spriteRect(core::CharacterId id, double x, double feetY);

// Un cuadro concreto: lista y posición dentro de ella.
struct SpriteFrame {
    Clip clip = Clip::Idle;
    int index = 0;

    bool operator==(const SpriteFrame&) const = default;
};

// Datos con los que se elige el cuadro. Es la entrada de la función pura selectFrame.
struct PoseInput {
    core::FighterState state = core::FighterState::Idle;
    double stateTime = 0.0;
    int animationFrame = 0;  // Fighter::animationFrame()
    // El KO de este luchador decidió el combate: usa MUERTE en vez de CAYENDO.
    bool knockoutDecidesMatch = false;
    int hitFrame = 0;  // cuadro de GOLPEADO retenido durante el aturdimiento
    // Solo para Victory: la animación de muerte del rival ya terminó y se celebra.
    bool celebrating = false;
    double celebrateTime = 0.0;  // segundos desde que empezó la celebración
};

// Elige el cuadro a dibujar. Pura: no usa SDL ni azar.
[[nodiscard]] SpriteFrame selectFrame(const FighterArt& art, const PoseInput& pose);

// Segundos que tarda en reproducirse por completo la muerte (MUERTE) de un personaje.
[[nodiscard]] double deathDuration(const FighterArt& art);

// Segundos que tarda en reproducirse por completo la animación de KO: MUERTE si el KO define el
// combate, CAYENDO en caso contrario.
[[nodiscard]] double knockoutDuration(const FighterArt& art, bool knockoutDecidesMatch);

// Verdadero si el luchador no está en KO o su animación de KO ya terminó. El legado mostraba el cartel
// de fin de ronda recién cuando el perdedor quedaba "caído muerto" (Combate.cpp:287).
[[nodiscard]] bool knockoutFinished(const core::Fighter& fighter, bool knockoutDecidesMatch);

// Estado de presentación de un luchador: lo que el legado guardaba en el sprite y core no sabe.
//  - Pose de golpe: cuadro al azar de GOLPEADO, fijo mientras dura el aturdimiento.
//  - Victoria: el ganador se queda en Idle hasta que el rival terminó de caer y luego celebra.
// El azar es solo de presentación y se inyecta (sembrable) como en core.
class FighterPresentation {
public:
    FighterPresentation(core::CharacterId id, core::RandomSource random);

    // Se llama una vez por tick, después de actualizar el combate. `matchDecidedByKnockOut` indica
    // que el combate terminó por KO (Match::result()->decidedByKnockOut).
    void update(double dt, const core::Fighter& self, const core::Fighter& opponent,
                bool matchDecidedByKnockOut);

    [[nodiscard]] SpriteFrame frame() const { return frame_; }

private:
    const FighterArt& art_;
    core::RandomSource random_;
    core::FighterState previousState_ = core::FighterState::Idle;
    double previousStateTime_ = 0.0;
    int hitFrame_ = 0;
    bool celebrating_ = false;
    double celebrateTime_ = 0.0;
    SpriteFrame frame_;
};

}  // namespace wf::ui
