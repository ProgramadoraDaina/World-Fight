#include "TestHarness.h"

#include "CombatTestSupport.h"
#include "core/combat/CombatConstants.h"
#include "core/combat/Random.h"
#include "ui/StageLayout.h"

#include <initializer_list>

using namespace std;
using namespace wf::core;
using namespace wf::test;
using namespace wf::ui;

namespace {

constexpr StageId kStages[] = {StageId::Dojo, StageId::Bamboo};
constexpr double kViewW = kLogicalWidth;

// Posiciones de cámara (borde izquierdo) que cubren todo el rango permitido de un escenario.
double leftmostCamera(const StageDescription& s) { return s.minX; }
double rightmostCamera(const StageDescription& s) { return s.maxX - kViewW; }

// La capa cubre todo el ancho de la vista [0, 1280] y todo el alto [0, 720].
bool coversView(const LayerRect& r) {
    return r.x <= 1e-6 && r.x + r.width >= kViewW - 1e-6 && r.y <= 1e-6 && r.y + r.height >= kLogicalHeight - 1e-6;
}

}  // namespace

TEST(camera_follows_the_midpoint_between_fighters) {
    for (const StageId id : kStages) {
        const StageDescription& s = stageDescription(id);
        const double middle = (s.minX + s.maxX) / 2.0;
        // Con los dos luchadores en el centro del escenario, la vista queda centrada en él.
        CHECK(near(stageCameraLeft(s, middle - 100.0, middle + 100.0), middle - kViewW / 2.0, 1e-9));
        // Solo importa el punto medio, no el orden.
        CHECK(near(stageCameraLeft(s, middle + 100.0, middle - 100.0), middle - kViewW / 2.0, 1e-9));
        CHECK(near(stageCameraLeft(s, middle - 30.0, middle - 30.0 + 60.0), middle - kViewW / 2.0, 1e-9));
    }
}

TEST(camera_clamps_at_both_stage_edges) {
    for (const StageId id : kStages) {
        const StageDescription& s = stageDescription(id);
        // Luchadores pegados a la pared izquierda y a la derecha del combate.
        CHECK(near(stageCameraLeft(s, 0.0, 100.0), leftmostCamera(s), 1e-9));
        CHECK(near(stageCameraLeft(s, kStageWidth - 100.0, kStageWidth), rightmostCamera(s), 1e-9));
        // Ni muy lejos del escenario cambia el borde.
        CHECK(near(stageCameraLeft(s, -5000.0, -4000.0), leftmostCamera(s), 1e-9));
        CHECK(near(stageCameraLeft(s, 9000.0, 9500.0), rightmostCamera(s), 1e-9));
    }
}

TEST(camera_never_shows_outside_the_stage) {
    for (const StageId id : kStages) {
        const StageDescription& s = stageDescription(id);
        for (double a = 0.0; a <= kStageWidth; a += 40.0) {
            for (double b = 0.0; b <= kStageWidth; b += 160.0) {
                const double left = stageCameraLeft(s, a, b);
                CHECK(left >= s.minX - 1e-9);
                CHECK(left + kViewW <= s.maxX + 1e-9);
            }
        }
    }
}

TEST(camera_keeps_both_fighters_in_view_at_max_distance) {
    for (const StageId id : kStages) {
        const StageDescription& s = stageDescription(id);
        for (double a = 0.0; a + kMaxFighterDistance <= kStageWidth; a += 25.0) {
            const double b = a + kMaxFighterDistance;
            const double left = stageCameraLeft(s, a, b);
            CHECK(a >= left && b <= left + kViewW);
        }
    }
}

TEST(camera_is_deterministic) {
    const StageDescription& s = stageDescription(StageId::Dojo);
    CHECK(stageCameraLeft(s, 300.0, 900.0) == stageCameraLeft(s, 300.0, 900.0));
    CHECK(stageCameraLeft(s, 300.0, 900.0) == stageCameraLeft(s, 900.0, 300.0));
}

TEST(stage_bounds_match_the_legacy_dojo_layer) {
    // Dojo: 1.35 W de ancho centrado sobre 1.25 W -> [-0.05 W, 1.30 W]; bambú: 1.25 W -> [0, 1.25 W].
    const StageDescription& dojo = stageDescription(StageId::Dojo);
    CHECK(near(dojo.minX, -0.05 * kLogicalWidth, 1e-9));
    CHECK(near(dojo.maxX, 1.30 * kLogicalWidth, 1e-9));
    const StageDescription& bamboo = stageDescription(StageId::Bamboo);
    CHECK(near(bamboo.minX, 0.0, 1e-9));
    CHECK(near(bamboo.maxX, kStageWidth, 1e-9));
}

TEST(layer_offset_is_camera_times_parallax_factor) {
    const StageLayer layer{"x.png", {-100.0, 20.0, 1600.0, 720.0}, 0.7};
    for (const double left : {-64.0, 0.0, 137.5, 384.0}) {
        const double center = left + kViewW / 2.0;
        const LayerRect r = layerOnScreen(layer, left);
        // Posición en el escenario = base + factor * centro de cámara; en pantalla se resta la cámara.
        CHECK(near(r.x + left, -100.0 + 0.7 * center, 1e-9));
        CHECK(near(r.y, 20.0, 1e-12));
        CHECK(near(r.width, 1600.0, 1e-12));
    }
    // Mover la cámara dx mueve la capa en pantalla (parallax - 1) * dx.
    const double dx = 50.0;
    const double before = layerOnScreen(layer, 100.0).x;
    const double after = layerOnScreen(layer, 100.0 + dx).x;
    CHECK(near(after - before, (0.7 - 1.0) * dx, 1e-9));
}

TEST(static_layer_moves_one_to_one_with_the_camera) {
    const StageLayer layer{"x.png", {10.0, 0.0, 100.0, 100.0}, 0.0};
    CHECK(near(layerOnScreen(layer, 0.0).x, 10.0, 1e-9));
    CHECK(near(layerOnScreen(layer, 200.0).x, -190.0, 1e-9));
}

TEST(far_layers_use_the_legacy_factors) {
    for (const StageId id : kStages) {
        const StageDescription& s = stageDescription(id);
        CHECK(s.back.size() == 3);
        CHECK(near(s.back[0].parallax, 1.2, 1e-12));
        CHECK(near(s.back[1].parallax, 0.7, 1e-12));
        CHECK(near(s.back[2].parallax, 0.0, 1e-12));
    }
}

TEST(layers_leave_no_gaps_anywhere_in_the_camera_range) {
    for (const StageId id : kStages) {
        const StageDescription& s = stageDescription(id);
        // Cielo y capa del dojo siempre cubren la vista; en el bambú la capa 1 también.
        const size_t opaque = id == StageId::Dojo ? 2 : 3;
        for (double left = leftmostCamera(s); left <= rightmostCamera(s) + 1e-9; left += 8.0) {
            CHECK(coversView(layerOnScreen(s.back[0], left)));
            CHECK(coversView(layerOnScreen(s.back[2], left)));
            if (opaque == 3) CHECK(coversView(layerOnScreen(s.back[1], left)));
        }
        const double leftEdge = leftmostCamera(s);
        const double rightEdge = rightmostCamera(s);
        CHECK(coversView(layerOnScreen(s.back[0], leftEdge)));
        CHECK(coversView(layerOnScreen(s.back[0], rightEdge)));
    }
}

TEST(floor_tiles_cover_the_whole_camera_range_without_seams) {
    for (const StageId id : kStages) {
        const StageDescription& s = stageDescription(id);
        const FloorTiles& f = s.floor;
        // Cada tile solapa al siguiente (paso = 0.9 * ancho).
        CHECK(near(f.step, f.tileWidth * 0.9, 1e-9));
        // Desde la izquierda de la vista hasta su derecha en la cámara más extrema hay tiles contiguos.
        const double first = f.startX;
        const double last = f.startX + (f.count - 1) * f.step + f.tileWidth;
        CHECK(first <= s.minX);
        CHECK(last >= s.maxX);
    }
}

TEST(bamboo_floor_is_the_physics_ground) {
    // kGroundY viene del suelo del bambú del legado (H - 74 * 1.7 * 0.5 * 2/3 = 678.07).
    const StageDescription& bamboo = stageDescription(StageId::Bamboo);
    CHECK(near(bamboo.legacyFloorY, 678.07, 0.01));
    CHECK(near(kGroundY, bamboo.legacyFloorY, 0.5));
    // El suelo del dojo del legado queda debajo de la pantalla (720): no se usa.
    CHECK(stageDescription(StageId::Dojo).legacyFloorY > kLogicalHeight);
}

TEST(bamboo_bottom_band_is_the_only_visible_one) {
    const StageDescription& bamboo = stageDescription(StageId::Bamboo);
    int visible = 0;
    for (const LayerRect& band : bamboo.blackBands) {
        if (band.y < kLogicalHeight && band.y + band.height > 0.0) ++visible;
    }
    CHECK(visible == 1);
    // Tapa el 10 % de abajo del tile: 0.1 * 125.8 * 2/3 px.
    CHECK(near(bamboo.blackBands[1].y, kLogicalHeight - 0.1 * bamboo.floor.tileHeight, 1e-9));
    for (const LayerRect& band : stageDescription(StageId::Dojo).blackBands) {
        CHECK(band.y >= kLogicalHeight || band.y + band.height <= 0.0);
    }
}

TEST(front_layers_are_fixed_to_the_stage) {
    for (const StageId id : kStages) {
        for (const StageLayer& layer : stageDescription(id).front) CHECK(near(layer.parallax, 0.0, 1e-12));
    }
    CHECK(stageDescription(StageId::Dojo).front.size() == 1);
    CHECK(stageDescription(StageId::Bamboo).front.size() == 2);
}

TEST(stage_pick_is_fifty_fifty_and_deterministic) {
    CHECK(pickStage(constantRandom(0.0)) == StageId::Dojo);
    CHECK(pickStage(constantRandom(0.49)) == StageId::Dojo);
    CHECK(pickStage(constantRandom(0.5)) == StageId::Bamboo);
    CHECK(pickStage(constantRandom(0.99)) == StageId::Bamboo);

    int dojo = 0;
    const RandomSource random = makeSeededRandom(1234);
    for (int i = 0; i < 1000; ++i) dojo += pickStage(random) == StageId::Dojo ? 1 : 0;
    CHECK(dojo > 400 && dojo < 600);

    const RandomSource a = makeSeededRandom(7);
    const RandomSource b = makeSeededRandom(7);
    for (int i = 0; i < 20; ++i) CHECK(pickStage(a) == pickStage(b));
}

TEST(indicator_sits_centered_above_the_hurtbox_with_a_margin) {
    const Rect hurtbox{500.0, 300.0, 120.0, 233.0};
    // P1.png mide 176x256: 0.3 * 2/3 de escala.
    const LayerRect r = indicatorRect(hurtbox, 176.0, 256.0);
    CHECK(near(r.width, 176.0 * 0.3 * kLegacyToLogical, 1e-9));
    CHECK(near(r.height, 256.0 * 0.3 * kLegacyToLogical, 1e-9));
    CHECK(near(r.x + r.width / 2.0, hurtbox.centerX(), 1e-9));
    // Margen de 4 px del legado entre la base del indicador y el borde superior de la hurtbox.
    CHECK(near(hurtbox.top - (r.y + r.height), 4.0 * kLegacyToLogical, 1e-9));
}
