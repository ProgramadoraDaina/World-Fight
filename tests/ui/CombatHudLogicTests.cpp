#include "TestHarness.h"

#include "CombatTestSupport.h"
#include "core/combat/CombatConstants.h"
#include "ui/CombatHudLogic.h"
#include "ui/FighterAnimations.h"

using namespace std;
using namespace wf::core;
using namespace wf::test;
using namespace wf::ui;

namespace {

constexpr double kTexW = 128.0;  // las texturas de la barra miden 128x16
constexpr double kTexH = 16.0;
constexpr double kEps = 1e-9;

MatchResult winnerResult(Player winner, bool byKnockOut) {
    return MatchResult{MatchOutcome::Winner, winner, CharacterId::Ryu, 1000, byKnockOut};
}

HudMessageInput roundOver(optional<Player> winner, int round, bool knockoutsFinished = true) {
    HudMessageInput input;
    input.phase = MatchPhase::RoundOver;
    input.lastRound = RoundResult{winner, RoundEnd::KnockOut};
    input.roundNumber = round;
    input.knockoutsFinished = knockoutsFinished;
    return input;
}

}  // namespace

TEST(life_fraction_is_clamped_to_zero_one) {
    CHECK(near(lifeFraction(100.0), 1.0, kEps));
    CHECK(near(lifeFraction(40.0), 0.4, kEps));
    CHECK(near(lifeFraction(0.0), 0.0, kEps));
    CHECK(near(lifeFraction(-12.0), 0.0, kEps));  // la vida puede quedar bajo cero tras un KO
    CHECK(near(lifeFraction(150.0), 1.0, kEps));
}

TEST(life_bars_are_mirrored_around_the_screen_center) {
    const LayerRect p1 = lifeBarRect(Player::One, kTexW, kTexH);
    const LayerRect p2 = lifeBarRect(Player::Two, kTexW, kTexH);
    // 128 px de textura x escala 4.25 x 2/3 = 362.67 px de ancho; 16 x 2.25 x 2/3 = 24 px de alto.
    CHECK(near(p1.width, 128.0 * 4.25 * kLegacyToLogical, kEps));
    CHECK(near(p1.height, 24.0, kEps));
    CHECK(near(p1.y, 20.0, kEps));
    CHECK(near(p2.y, 20.0, kEps));
    // Centros en W/2 -+ 0.275 W.
    CHECK(near(p1.x + p1.width / 2.0, 640.0 - 0.275 * 1280.0, kEps));
    CHECK(near(p2.x + p2.width / 2.0, 640.0 + 0.275 * 1280.0, kEps));
    // Simétricas respecto al centro de la pantalla y sin salirse de ella.
    CHECK(near(p1.x, 1280.0 - (p2.x + p2.width), kEps));
    CHECK(p1.x > 0.0);
    CHECK(p2.x + p2.width < 1280.0);
}

TEST(life_fill_shrinks_toward_the_outer_edge_of_each_bar) {
    const LayerRect bar1 = lifeBarRect(Player::One, kTexW, kTexH);
    const LayerRect bar2 = lifeBarRect(Player::Two, kTexW, kTexH);

    const LayerRect full1 = lifeFillRect(Player::One, kTexW, kTexH, 100.0);
    CHECK(near(full1.x, bar1.x, kEps));
    CHECK(near(full1.width, bar1.width, kEps));

    // P1 anclada a su borde izquierdo, P2 a su borde derecho.
    const LayerRect half1 = lifeFillRect(Player::One, kTexW, kTexH, 50.0);
    CHECK(near(half1.x, bar1.x, kEps));
    CHECK(near(half1.width, bar1.width / 2.0, kEps));
    const LayerRect half2 = lifeFillRect(Player::Two, kTexW, kTexH, 50.0);
    CHECK(near(half2.x + half2.width, bar2.x + bar2.width, kEps));
    CHECK(near(half2.width, bar2.width / 2.0, kEps));

    const LayerRect empty = lifeFillRect(Player::Two, kTexW, kTexH, -5.0);
    CHECK(near(empty.width, 0.0, kEps));
    CHECK(near(half1.height, bar1.height, kEps));
}

TEST(clock_text_is_minutes_and_seconds_from_the_ceil_seconds) {
    CHECK(clockText(180) == "03:00");  // el legado arrancaba en 02:59 (ver COMBAT_RULES #15)
    CHECK(clockText(179) == "02:59");
    CHECK(clockText(65) == "01:05");
    CHECK(clockText(59) == "00:59");
    CHECK(clockText(9) == "00:09");
    CHECK(clockText(0) == "00:00");
    CHECK(clockText(-3) == "00:00");
}

TEST(texts_are_laid_out_like_the_legacy_hud) {
    CHECK(near(centeredLeft(200.0), 540.0, kEps));
    // El puntaje de P1 termina en W/2 - 0.1 W y el de P2 empieza en W/2 + 0.1 W.
    CHECK(near(scoreLeft(Player::One, 100.0) + 100.0, 512.0, kEps));
    CHECK(near(scoreLeft(Player::Two, 100.0), 768.0, kEps));
    CHECK(near(kHudClockFontSize, 56.0 * 2.0 / 3.0, kEps));
    CHECK(near(kHudClockY, 50.0 * 2.0 / 3.0, kEps));
}

TEST(buttons_are_centered_and_use_the_legacy_sizes) {
    const LayerRect pause = pauseButtonRect();
    CHECK(near(pause.x + pause.width / 2.0, 640.0, kEps));
    CHECK(near(pause.y + pause.height / 2.0, 360.0, kEps));
    CHECK(near(pause.width, 330.0 * kLegacyToLogical, kEps));
    CHECK(near(pause.height, 80.0 * kLegacyToLogical, kEps));

    const LayerRect save = saveButtonRect(300.0);
    CHECK(near(save.width, 300.0 + 40.0 * kLegacyToLogical, kEps));
    CHECK(near(save.x + save.width / 2.0, 640.0, kEps));
    CHECK(near(save.y + save.height / 2.0, 300.0, kEps));  // (H / 2) / 1.2: por encima del cartel
}

TEST(no_message_while_fighting) {
    HudMessageInput input;
    input.phase = MatchPhase::Fighting;
    CHECK(hudMessage(input).kind == HudMessageKind::None);
}

TEST(round_banner_names_the_winner_and_the_round) {
    const HudMessage one = hudMessage(roundOver(Player::One, 1));
    CHECK(one.kind == HudMessageKind::RoundResult);
    CHECK(one.text == "Jugador 1 Gano la ronda #1!");
    CHECK(!one.offersSaveScore);
    CHECK(hudMessage(roundOver(Player::Two, 3)).text == "Jugador 2 Gano la ronda #3!");
}

TEST(round_banner_for_a_drawn_round_is_es_un_empate) {
    const HudMessage draw = hudMessage(roundOver(nullopt, 2));
    CHECK(draw.kind == HudMessageKind::RoundResult);
    CHECK(draw.text == "Es un empate!");
}

TEST(round_banner_waits_for_the_knockout_animation) {
    // Legado: el cartel aparece cuando el perdedor terminó de caer.
    CHECK(hudMessage(roundOver(Player::One, 1, false)).kind == HudMessageKind::None);
    CHECK(hudMessage(roundOver(Player::One, 1, true)).kind == HudMessageKind::RoundResult);
}

TEST(match_over_announces_the_winner_with_the_save_button) {
    HudMessageInput input;
    input.phase = MatchPhase::MatchOver;
    input.result = winnerResult(Player::Two, true);
    const HudMessage message = hudMessage(input);
    CHECK(message.kind == HudMessageKind::MatchResult);
    CHECK(message.text == "Jugador 2 gano la batalla!");
    CHECK(message.offersSaveScore);

    // Ganar por tiempo o por el desempate da el mismo cartel.
    input.result = winnerResult(Player::One, false);
    CHECK(hudMessage(input).text == "Jugador 1 gano la batalla!");
}

TEST(match_over_without_winner_is_es_un_empate_and_saves_nothing) {
    HudMessageInput input;
    input.phase = MatchPhase::MatchOver;
    input.result = MatchResult{MatchOutcome::BothLose, nullopt, nullopt, 0, false};
    const HudMessage message = hudMessage(input);
    CHECK(message.kind == HudMessageKind::MatchResult);
    CHECK(message.text == "Es un empate!");
    CHECK(!message.offersSaveScore);
}

TEST(top_label_is_fight_except_in_the_tie_break_round) {
    CHECK(topLabelText(false) == "Fight!");
    CHECK(topLabelText(true) == "Ronda de desempate!");
}

TEST(knockout_duration_depends_on_which_animation_plays) {
    const FighterArt& ryu = fighterArt(CharacterId::Ryu);
    // Ryu: CAYENDO 4 cuadros, MUERTE 9 cuadros, a 1/3 s cada uno (COMBAT_RULES: 1.33 s y 3.00 s).
    CHECK(near(knockoutDuration(ryu, false), 4.0 / 3.0, kEps));
    CHECK(near(knockoutDuration(ryu, true), 3.0, kEps));
}
