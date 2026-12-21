#include "ui/StageLayout.h"

#include "core/combat/CombatConstants.h"

#include <algorithm>

using namespace std;
using namespace wf::core;

namespace wf::ui {

namespace {

constexpr double kW = kLogicalWidth;
constexpr double kH = kLogicalHeight;
constexpr double kStageW = kStageWidth;  // escenarioAncho del legado (1.25 * W)
constexpr double kK = kLegacyToLogical;

// Rellenos del legado alrededor del suelo.
constexpr double kTileOverlapStep = 0.9;  // los tiles se dibujan cada 0.9 * ancho
constexpr double kTileStartX = -100.0;    // x del primer tile, en píxeles del legado
constexpr double kBandWidth = 1.5 * kStageW;
constexpr double kBandHeight = kH / 4.0;
constexpr double kBandX = -0.2 * kStageW;

// Rectángulo de una textura estirada a (sx, sy) veces su tamaño nativo.
constexpr LayerRect scaled(double textureWidth, double textureHeight, double sx, double sy, double x,
                           double y) {
    return {x, y, textureWidth * sx, textureHeight * sy};
}

FloorTiles makeFloor(const char* path, double textureWidth, double textureHeight, double legacyScaleY,
                     double layerBottom) {
    FloorTiles floor;
    floor.path = path;
    // Los píxeles nativos de la textura y la escala vertical son longitudes del legado.
    floor.tileWidth = textureWidth * kK;
    floor.tileHeight = textureHeight * legacyScaleY * kK;
    floor.y = layerBottom - floor.tileHeight;
    floor.startX = kTileStartX * kK;
    floor.step = floor.tileWidth * kTileOverlapStep;
    // Legado: i va de 0 a tam + 3 con tam = (int)(escenarioAncho / anchoDelTile).
    floor.count = static_cast<int>(kStageW / floor.tileWidth) + 4;
    return floor;
}

StageDescription makeDojo() {
    StageDescription s;
    s.id = StageId::Dojo;

    // Capa 0 (cielo.png, 1024x512): ancho 1.25 W, alto H. x = camara * 1.2 - W / 1.3 (updateFondo).
    const LayerRect sky = scaled(1024, 512, kW / 1024 * 1.25, kH / 512, 0.0, 0.0);
    // Capa 1 (arboles.png, 791x315): escala uniforme 0.8 * W / ancho, y fija en 0.4 * H.
    const double treeScale = kW / 791 * 0.8;
    // Capa 2 (dojo.png, 1024x341): 1.35 W de ancho y 2 * W / 1024 de escala vertical, centrada
    // respecto del escenario (no de la pantalla) y verticalmente respecto de la pantalla. Es más alta que
    // la pantalla: sobresale por arriba y por abajo.
    LayerRect dojo = scaled(1024, 341, kW / 1024 * 1.35, kW / 1024 * 2.0, 0.0, 0.0);
    dojo.x = (kStageW - dojo.width) / 2.0;
    dojo.y = (kH - dojo.height) / 2.0;

    s.back = {
        {"Stage/Dojo/cielo.png", {-kW / 1.3, (kH - sky.height) / 2.0, sky.width, sky.height}, 1.2},
        {"Stage/Dojo/arboles.png", {-kW / 4.25, 0.4 * kH, 791 * treeScale, 315 * treeScale}, 0.7},
        {"Stage/Dojo/dojo.png", dojo, 0.0},
    };

    const double dojoBottom = dojo.y + dojo.height;
    s.floor = makeFloor("Stage/Dojo/piso.png", 245, 62, 1.3, dojoBottom);

    // Franja negra superior (termina en el borde superior del dojo) e inferior (empieza en su borde
    // inferior). Con la pantalla de 720 p ninguna se ve: el dojo sobresale.
    s.blackBands = {
        {kBandX, dojo.y - kBandHeight, kBandWidth, kBandHeight},
        {kBandX, dojoBottom, kBandWidth, kBandHeight},
    };

    // luz.png (512x470): 0.6 W x 0.74 W / 512 de escala; pegada al borde derecho del dojo (el legado
    // resta el ANCHO del dojo, no su posición) y a su borde superior.
    const LayerRect light = scaled(512, 470, kW / 512 * 0.6, kW / 512 * 0.74, 0.0, dojo.y);
    s.front = {{"Stage/Dojo/luz.png", {dojo.width - light.width, light.y, light.width, light.height}, 0.0}};

    s.minX = dojo.x;
    s.maxX = dojo.x + dojo.width;
    s.legacyFloorY = dojoBottom - s.floor.tileHeight;
    return s;
}

StageDescription makeBamboo() {
    StageDescription s;
    s.id = StageId::Bamboo;

    // Capas 0 a 2 (1.png, 2.png, 3.png; 1024x512/513): 1.25 W de ancho y H de alto, centradas.
    const LayerRect farLayer = scaled(1024, 512, kW / 1024 * 1.25, kH / 512, 0.0, 0.0);
    const LayerRect midLayer = scaled(1024, 513, kW / 1024 * 1.25, kH / 513, 0.0, 0.0);
    LayerRect nearLayer = scaled(1024, 513, kW / 1024 * 1.25, kH / 513, 0.0, 0.0);
    // Legado: la capa 2 nunca se posiciona (el código ubica por error la capa 0, fondo_combate.cpp:143), así
    // que queda en (0, 0). Se porta lo que ese renglón quería hacer: centrarla sobre el escenario, como
    // el dojo, lo que da el mismo (0, 0) visible.
    nearLayer.x = (kStageW - nearLayer.width) / 2.0;
    nearLayer.y = (kH - nearLayer.height) / 2.0;

    s.back = {
        {"Stage/Bamboo/1.png", {-kW / 1.3, (kH - farLayer.height) / 2.0, farLayer.width, farLayer.height}, 1.2},
        {"Stage/Bamboo/2.png", {-kW / 2.25, (kH - midLayer.height) / 2.0, midLayer.width, midLayer.height}, 0.7},
        {"Stage/Bamboo/3.png", nearLayer, 0.0},
    };

    const double layerBottom = nearLayer.y + nearLayer.height;
    s.floor = makeFloor("Stage/Bamboo/4.png", 250, 74, 1.7, layerBottom);

    // La franja inferior tapa el 10 % de abajo del tile: es la única que se ve en pantalla.
    s.blackBands = {
        {kBandX, nearLayer.y - kBandHeight, kBandWidth, kBandHeight},
        {kBandX, layerBottom - s.floor.tileHeight + s.floor.tileHeight * kTileOverlapStep, kBandWidth,
         kBandHeight},
    };

    // 5.png (512x499) se dibuja dos veces (legado: drawCapasAdelante).
    const LayerRect leaves = scaled(512, 499, kW / 512 * 0.6, kW / 512 * 0.74, 0.0, nearLayer.y);
    s.front = {
        {"Stage/Bamboo/5.png", {nearLayer.width - leaves.width, leaves.y, leaves.width, leaves.height}, 0.0},
        {"Stage/Bamboo/5.png", {nearLayer.width / 1.7 - leaves.width, leaves.y, leaves.width, leaves.height}, 0.0},
    };

    s.minX = nearLayer.x;
    s.maxX = nearLayer.x + nearLayer.width;
    // El suelo físico del bambú está a la mitad del tile (fondo_combate.cpp:178).
    s.legacyFloorY = layerBottom - s.floor.tileHeight * 0.5;
    return s;
}

}  // namespace

const StageDescription& stageDescription(StageId id) {
    static const StageDescription dojo = makeDojo();
    static const StageDescription bamboo = makeBamboo();
    return id == StageId::Dojo ? dojo : bamboo;
}

StageId pickStage(const RandomSource& random) {
    return random() < 0.5 ? StageId::Dojo : StageId::Bamboo;
}

double stageCameraLeft(const StageDescription& stage, double fighterAX, double fighterBX) {
    const double lowest = stage.minX + kW / 2.0;
    const double highest = stage.maxX - kW / 2.0;
    const double middle = (fighterAX + fighterBX) / 2.0;
    // Si el escenario fuera más angosto que la vista, se centra en vez de invertir el rango.
    const double center = lowest <= highest ? clamp(middle, lowest, highest) : (stage.minX + stage.maxX) / 2.0;
    return center - kW / 2.0;
}

LayerRect layerOnScreen(const StageLayer& layer, double cameraLeft) {
    const double center = cameraLeft + kW / 2.0;
    const double stageX = layer.base.x + layer.parallax * center;
    return {stageX - cameraLeft, layer.base.y, layer.base.width, layer.base.height};
}

LayerRect floorTileOnScreen(const FloorTiles& floor, int index, double cameraLeft) {
    return {floor.startX + index * floor.step - cameraLeft, floor.y, floor.tileWidth, floor.tileHeight};
}

LayerRect bandOnScreen(const LayerRect& band, double cameraLeft) {
    return {band.x - cameraLeft, band.y, band.width, band.height};
}

LayerRect indicatorRect(const Rect& hurtbox, double textureWidth, double textureHeight) {
    const double width = textureWidth * kIndicatorScale * kK;
    const double height = textureHeight * kIndicatorScale * kK;
    const double margin = 4.0 * kK;
    return {hurtbox.centerX() - width * 0.5, hurtbox.top - height - margin, width, height};
}

}  // namespace wf::ui
