#pragma once

#include "core/combat/Geometry.h"
#include "core/combat/Random.h"

#include <cstddef>
#include <vector>

// Geometría del escenario de combate SIN SDL: capas con parallax, suelo en mosaico, franjas negras,
// capas delanteras, cámara que sigue a los luchadores e indicadores P1/P2. Al no incluir SDL se puede
// probar en tests/ui. Dibujar es trabajo de ui/CombatStage.
//
// Todo viene de fondo_combate.cpp / Combate.cpp del legado. El legado usaba la resolución del
// escritorio; aquí se usa el escenario lógico 1280x720 (ver docs/COMBAT_RULES.md, decisión 1): lo que
// escalaba con el ancho W usa W = 1280 y las longitudes en píxeles del legado se multiplican por
// kLegacyToLogical.

namespace wf::ui {

// Los dos escenarios del legado (`tipo` 1 y 2). El legado elegía uno al azar al crear el combate.
enum class StageId { Dojo, Bamboo };
inline constexpr std::size_t kStageCount = 2;

// Rectángulo en píxeles lógicos. Según la función, el origen es el escenario o la pantalla.
struct LayerRect {
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;
};

// Una textura estirada sobre un rectángulo. La posición horizontal sigue a la cámara:
//   x_escenario = base.x + parallax * centroDeCámara
// Con parallax 0 la capa está fija al escenario (se mueve en pantalla a la velocidad de la cámara);
// con 1 queda fija a la pantalla. El legado usa 1.2 y 0.7 en las capas lejanas (updateFondo).
struct StageLayer {
    const char* path = "";  // relativa a la raíz de assets
    LayerRect base;
    double parallax = 0.0;
};

// Suelo en mosaico (capasAtras[3]): el mismo tile repetido con solapamiento del 10 %.
struct FloorTiles {
    const char* path = "";
    double tileWidth = 0.0;
    double tileHeight = 0.0;
    double y = 0.0;       // borde superior de los tiles
    double startX = 0.0;  // x del primer tile
    double step = 0.0;    // separación entre tiles (0.9 * ancho)
    int count = 0;
};

struct StageDescription {
    StageId id = StageId::Dojo;
    // Capas traseras 0..2, de la más lejana a la más cercana. La última (el "dojo") define hasta dónde
    // puede llegar la cámara.
    std::vector<StageLayer> back;
    FloorTiles floor;
    // Franjas negras (margenes_negros) dibujadas encima de las capas traseras. Coordenadas de escenario.
    std::vector<LayerRect> blackBands;
    // Capas dibujadas sobre los luchadores (capasAdelante).
    std::vector<StageLayer> front;
    // Límites horizontales del escenario para la cámara (borde izquierdo y derecho de la capa 2).
    double minX = 0.0;
    double maxX = 0.0;
    // Y del suelo que calculaba el legado (borde superior del suelo físico) convertida a 1280x720.
    // Solo de referencia: la línea de los pies real es core::kGroundY.
    double legacyFloorY = 0.0;
};

[[nodiscard]] const StageDescription& stageDescription(StageId id);

// El legado sorteaba 50/50 (`rand() % 100 < 50` -> dojo). `random` es uniforme en [0, 1).
[[nodiscard]] StageId pickStage(const core::RandomSource& random);

// Borde izquierdo de la cámara (en x de escenario) para una vista de kLogicalWidth. Sigue el punto medio
// entre los dos luchadores y no sale del escenario (Combate.cpp:398-423). No hay zoom ni seguimiento
// vertical: el centro vertical es fijo.
[[nodiscard]] double stageCameraLeft(const StageDescription& stage, double fighterAX, double fighterBX);

// Rectángulo en pantalla de una capa con parallax para una cámara dada (borde izquierdo).
[[nodiscard]] LayerRect layerOnScreen(const StageLayer& layer, double cameraLeft);

// Rectángulo en pantalla del tile `index` del suelo.
[[nodiscard]] LayerRect floorTileOnScreen(const FloorTiles& floor, int index, double cameraLeft);

// Rectángulo en pantalla de una franja negra.
[[nodiscard]] LayerRect bandOnScreen(const LayerRect& band, double cameraLeft);

// Indicador P1/P2 sobre un luchador (Jugador::ubicarIndicador): centrado sobre la hurtbox y encima de
// su borde superior con un margen fijo de 4 px del legado. La textura se dibuja a escala 0.3, y tanto
// la escala como el margen se multiplican por kLegacyToLogical. `hurtbox` y el resultado están en
// coordenadas de escenario.
inline constexpr double kIndicatorScale = 0.3;
[[nodiscard]] LayerRect indicatorRect(const core::Rect& hurtbox, double textureWidth, double textureHeight);

}  // namespace wf::ui
