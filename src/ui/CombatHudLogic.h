#pragma once

#include "core/CharacterSelection.h"
#include "core/combat/CombatConstants.h"
#include "core/combat/Match.h"
#include "ui/StageLayout.h"

#include <cstdint>
#include <optional>
#include <string>

// Lógica del HUD de combate SIN SDL: geometría de las barras de vida, texto del reloj, tamaños y
// posiciones de los textos, y qué mensaje corresponde a cada fase del combate. Dibujar es trabajo de
// ui/CombatHud.
//
// Todo viene de BarraDeVida.cpp, Reloj.cpp y Combate.cpp del legado. La vista del legado medía lo mismo
// que el escritorio; aquí es 1280x720: lo que escalaba con el ancho W usa W = 1280 y las longitudes en
// píxeles del legado se multiplican por kLegacyToLogical.

namespace wf::ui {

struct HudColor {
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
    std::uint8_t a = 255;
};

inline constexpr HudColor kHudRed{204, 0, 0, 255};       // "Fight!", reloj y cartel de ronda
inline constexpr HudColor kHudGray{120, 120, 120, 255};  // puntajes
inline constexpr HudColor kHudWhite{255, 255, 255, 255};
inline constexpr HudColor kHudButton{212, 43, 43, 255};  // fondo de los botones rojos
inline constexpr std::uint8_t kHudOverlayAlpha = 128;    // velo negro de pausa y carteles

// Fuentes (rutas relativas a assets) y tamaños. Los tamaños del legado son píxeles de SFML.
inline constexpr const char* kHudArcadeFont = "fonts/arcade.ttf";
inline constexpr const char* kHudClockFont = "fonts/Kanit.ttf";
inline constexpr double kHudClockFontSize = 56.0 * core::kLegacyToLogical;
inline constexpr double kHudFightFontSize = 20.0 * core::kLegacyToLogical;
inline constexpr double kHudScoreFontSize = 40.0 * core::kLegacyToLogical;
inline constexpr double kHudMessageFontSize = 47.0 * core::kLegacyToLogical;  // cartel de ronda y de combate
inline constexpr double kHudSaveButtonFontSize = 21.0 * core::kLegacyToLogical;
inline constexpr double kHudPauseButtonFontSize = 18.0 * core::kLegacyToLogical;

// Textos del legado (sin tildes, tal cual).
inline constexpr const char* kHudFightText = "Fight!";
inline constexpr const char* kHudDrawText = "Es un empate!";
inline constexpr const char* kHudSaveScoreText = "Presiona ENTER para guardar puntos";
inline constexpr const char* kHudBackToMenuText = "Regresar al Menu";
// Añadido del port (el legado no tenía desempate): reemplaza al "Fight!" durante esa ronda.
inline constexpr const char* kHudTieBreakText = "Ronda de desempate!";

// --- Barras de vida (BarraDeVida.cpp) ---------------------------------------------------------------

// Las tres texturas de la barra miden lo mismo (128x16) y se dibujan a escala 4.25 x 2.25 del legado.
inline constexpr double kLifeBarScaleX = 4.25 * core::kLegacyToLogical;
inline constexpr double kLifeBarScaleY = 2.25 * core::kLegacyToLogical;

// Fracción de vida (0..1) que llena la barra: el legado recortaba el porcentaje a [0, 100].
[[nodiscard]] double lifeFraction(double life);

// Marco de la barra de un jugador en pantalla: centrado en W/2 -+ 0.275 W, con el borde superior a
// 30 px del legado.
[[nodiscard]] LayerRect lifeBarRect(core::Player player, double textureWidth, double textureHeight);

// Parte llena: el legado achicaba la escala horizontal de la textura entera (no la recorta). La barra
// del P1 queda anclada a su borde izquierdo y la del P2 al derecho.
[[nodiscard]] LayerRect lifeFillRect(core::Player player, double textureWidth, double textureHeight,
                                     double life);

// --- Reloj (Reloj.cpp) ---------------------------------------------------------------------------------

// "mm:ss" a partir de los segundos enteros que muestra Round::displaySeconds().
[[nodiscard]] std::string clockText(int displaySeconds);

// --- Textos sueltos --------------------------------------------------------------------------------------

inline constexpr double kHudFightY = 40.0 * core::kLegacyToLogical;
inline constexpr double kHudClockY = 50.0 * core::kLegacyToLogical;
inline constexpr double kHudScoreY = 70.0 * core::kLegacyToLogical;

// Borde izquierdo de un texto centrado en la pantalla (el "Fight!", el reloj y el cartel de ronda).
[[nodiscard]] double centeredLeft(double textWidth);

// Borde izquierdo del puntaje: el de P1 termina en W/2 - 0.1 W (alineado a la derecha) y el de P2
// empieza en W/2 + 0.1 W.
[[nodiscard]] double scoreLeft(core::Player player, double textWidth);

// --- Botones y velo --------------------------------------------------------------------------------------

// Botón rojo "Regresar al Menu" de la pausa: 330x80 del legado, centrado en la pantalla.
[[nodiscard]] LayerRect pauseButtonRect();

// Botón rojo del fin de combate: ancho del texto + 40 px del legado, alto 80, centrado en x y a
// (alto / 2) / 1.2 en y.
[[nodiscard]] LayerRect saveButtonRect(double textWidth);

// Centro de pantalla (donde van el cartel de ronda y el de fin de combate).
[[nodiscard]] double screenCenterX();
[[nodiscard]] double screenCenterY();

// --- Mensajes según la fase --------------------------------------------------------------------------------

enum class HudMessageKind {
    None,
    RoundResult,  // cartel rojo de fin de ronda (con velo)
    MatchResult,  // cartel blanco de fin de combate (con velo y, si hay ganador, botón de guardar)
};

struct HudMessage {
    HudMessageKind kind = HudMessageKind::None;
    std::string text;
    bool offersSaveScore = false;  // el combate tuvo ganador: se muestra "Presiona ENTER para guardar puntos"
};

struct HudMessageInput {
    core::MatchPhase phase = core::MatchPhase::Fighting;
    std::optional<core::RoundResult> lastRound;
    std::optional<core::MatchResult> result;
    int roundNumber = 1;
    // Las animaciones de KO ya terminaron (o nadie cayó): el legado mostraba el cartel recién entonces.
    bool knockoutsFinished = true;
};

// Texto del cartel de fin de ronda: "Jugador N Gano la ronda #R!" o "Es un empate!".
[[nodiscard]] std::string roundResultText(const std::optional<core::Player>& winner, int roundNumber);

// Texto del cartel de fin de combate: "Jugador N gano la batalla!" o "Es un empate!" (sin ganador).
[[nodiscard]] std::string matchResultText(const std::optional<core::MatchResult>& result);

[[nodiscard]] HudMessage hudMessage(const HudMessageInput& input);

// Texto de la etiqueta fija de arriba: "Fight!" (el legado la dibujaba siempre).
[[nodiscard]] std::string topLabelText(bool tieBreakRound);

}  // namespace wf::ui
