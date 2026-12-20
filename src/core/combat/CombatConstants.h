#pragma once

// Números de combate ajustables. Cada valor deriva del juego legado (ver docs/COMBAT_RULES.md,
// sección "Decisions for the port"). Unidades: píxeles lógicos (1280x720), segundos, y crece hacia abajo.

namespace wf::core {

inline constexpr double kLogicalWidth = 1280.0;
inline constexpr double kLogicalHeight = 720.0;

// Los píxeles de salto/gravedad/cajas del legado asumen una referencia de 1920x1080. Toda longitud
// en píxeles del legado se multiplica por este factor (2/3). Los valores horizontales que el legado
// escalaba con el ancho W del escritorio usan W = kLogicalWidth directamente, lo que da el mismo factor.
inline constexpr double kLegacyToLogical = kLogicalHeight / 1080.0;

// Escenario: x en [0, kStageWidth] (legado 1.25 * W). La cámara es asunto de ui.
inline constexpr double kStageWidth = 1.25 * kLogicalWidth;
// Línea de los pies (base de la hurtbox). Es el suelo del escenario de bambú del legado convertido a
// 720 p: H - 74 * 1.7 * 0.5 px = 678.07 (fondo_combate.cpp:178). El suelo del dojo daría 732.5, por debajo
// del borde de la pantalla, así que se usa la misma línea para los dos escenarios (ver docs/MIGRATION.md).
inline constexpr double kGroundY = 678.0;
// Los luchadores no pueden alejarse más que esto (legado 0.97 * W).
inline constexpr double kMaxFighterDistance = 0.97 * kLogicalWidth;
inline constexpr double kSpawnPlayer1X = (kStageWidth / 5.0) * 1.52;
inline constexpr double kSpawnPlayer2X = (kStageWidth / 5.0) * 3.4;

// Movimiento. Legado: caminar W*0.0042 px/tick, salto -20 px/tick, gravedad 0.7 px/tick^2 a 60 tps.
inline constexpr double kWalkSpeed = 0.252 * kLogicalWidth;                // ~322.6 px/s
inline constexpr double kJumpSpeed = 1200.0 * kLegacyToLogical;            // 800 px/s
inline constexpr double kGravity = 2520.0 * kLegacyToLogical;              // 1680 px/s^2

// Duración de un cuadro de animación (legado 0.1 s por cuadro).
inline constexpr double kAnimationFrameSeconds = 0.1;

// Vida, daño y puntaje.
inline constexpr double kMaxLife = 100.0;
inline constexpr double kPunchDamage = 10.0;
inline constexpr double kKickDamage = 5.0;
inline constexpr int kPunchScore = 300;
inline constexpr int kKickScore = 100;
// Ambos luchadores ganan esto por segundo de tiempo de ronda simulado (legado: 100/s; reducido por
// decisión del usuario).
inline constexpr double kTimeBonusPerSecond = 10.0;

// Reacción al golpe. Retroceso del legado: 22 px (puño) / 32 px (patada) en 5 ticks.
inline constexpr double kPunchKnockbackDistance = 22.0 * kLegacyToLogical;
inline constexpr double kKickKnockbackDistance = 32.0 * kLegacyToLogical;
inline constexpr double kKnockbackSeconds = 5.0 / 60.0;
inline constexpr double kHitStunSeconds = 1.0;
// Empuje de la caída por KO: legado 431.7 px en 56 ticks.
inline constexpr double kKnockoutPushDistance = 431.7 * kLegacyToLogical;
inline constexpr double kKnockoutPushSeconds = 56.0 / 60.0;

// Shock: tras un golpe, vida <= umbral y una tirada por debajo de la probabilidad.
inline constexpr double kShockLifeThreshold = 40.0;
inline constexpr double kShockChance = 0.30;
inline constexpr double kShockSeconds = 2.0;

inline constexpr double kPunchCooldownSeconds = 3.0;

// Ronda y combate.
inline constexpr double kRoundSeconds = 180.0;
inline constexpr double kRoundOverSeconds = 6.0;
inline constexpr int kRoundsToWin = 2;
// Tras esta cantidad de rondas empatadas consecutivas, la siguiente es el desempate: su ganador gana
// el combate directamente; si también empata, el combate termina sin ganador.
inline constexpr int kDrawsBeforeTieBreak = 3;

// Tolerancia para comparar temporizadores float acumulados contra sus objetivos.
inline constexpr double kTimeEpsilon = 1e-6;

}  // namespace wf::core
