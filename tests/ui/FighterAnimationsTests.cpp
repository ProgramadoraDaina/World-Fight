#include "TestHarness.h"

#include "CombatTestSupport.h"
#include "core/combat/CharacterCombatData.h"
#include "core/combat/CombatConstants.h"
#include "core/combat/Fighter.h"
#include "ui/FighterAnimations.h"

#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <vector>

using namespace std;
using namespace wf::core;
using namespace wf::test;
using namespace wf::ui;

namespace {

constexpr CharacterId kAll[] = {CharacterId::Ryu, CharacterId::Joseph, CharacterId::Camila, CharacterId::Moon};

// Lleva a un luchador a KO con golpes de puño (vida 100, 10 de daño cada uno).
void knockOut(Fighter& fighter) {
    const RandomSource noShock = constantRandom(0.99);
    for (int i = 0; i < 10; ++i) fighter.receiveHit(AttackKind::Punch, 1, noShock);
}

void tick(Fighter& fighter, int ticks) {
    for (int i = 0; i < ticks; ++i) fighter.update(kDt, FighterInput{});
}

}  // namespace

TEST(attack_clips_match_core_frame_counts) {
    for (const CharacterId id : kAll) {
        const FighterArt& art = fighterArt(id);
        const CharacterCombatData& data = combatData(id);
        CHECK(static_cast<int>(art.clip(Clip::Punch).size()) == data.punch.frames);
        CHECK(static_cast<int>(art.clip(Clip::Kick).size()) == data.kick.frames);
        // Los cuadros activos caen dentro de la animación.
        CHECK(data.punch.activeLast < data.punch.frames);
        CHECK(data.kick.activeLast < data.kick.frames);
    }
}

TEST(every_clip_has_frames) {
    for (const CharacterId id : kAll) {
        for (const auto& frames : fighterArt(id).frames) CHECK(!frames.empty());
    }
}

TEST(legacy_lists_keep_repeats_and_borrowed_frames) {
    const string moonPunch = "SpriteM/Ataque Punio/SpriteMGolpe";
    const auto& punch = fighterArt(CharacterId::Moon).clip(Clip::Punch);
    const vector<int> order = {1, 2, 3, 4, 5, 4, 3, 1};
    CHECK(punch.size() == order.size());
    for (size_t i = 0; i < order.size() && i < punch.size(); ++i) {
        CHECK(punch[i] == moonPunch + to_string(order[i]) + ".png");
    }
    // CAYENDO de Ryu toma prestados dos cuadros de la carpeta de muerte.
    const auto& fall = fighterArt(CharacterId::Ryu).clip(Clip::Fall);
    CHECK(fall.size() == 4);
    CHECK(fall[2] == "SpriteR/Muerte/SpriteRMuerte4.png");
    CHECK(fall[3] == "SpriteR/Muerte/SpriteRMuerte6.png");
    // Los cuadros de reposo de Camila están en la raíz de su carpeta.
    CHECK(fighterArt(CharacterId::Camila).clip(Clip::Idle)[0] == "SpriteC/SpriteC1.png");
    CHECK(fighterArt(CharacterId::Camila).clip(Clip::Victory).size() == 17);
    CHECK(fighterArt(CharacterId::Joseph).clip(Clip::Shock).size() == 1);
}

// El sprite dibujado es exactamente la caja de sprite de core, y la hurtbox cae dentro de él.
TEST(sprite_rect_comes_from_core_and_contains_hurtbox) {
    for (const CharacterId id : kAll) {
        for (const Facing facing : {Facing::Left, Facing::Right}) {
            Fighter fighter(id);
            fighter.reset(640.0, facing);
            const Rect hurt = fighter.hurtbox();
            const SpriteRect sprite = spriteRect(id, fighter.x(), fighter.y());
            const Rect expected = worldRect(combatData(id).sprite, fighter.x(), fighter.y(), 1);

            CHECK(near(sprite.x, expected.left, 1e-9));
            CHECK(near(sprite.y, expected.top, 1e-9));
            CHECK(near(sprite.width, expected.width, 1e-9));
            CHECK(near(sprite.height, expected.height, 1e-9));
            CHECK(hurt.left >= sprite.x);
            CHECK(hurt.right() <= sprite.x + sprite.width);
            CHECK(hurt.top >= sprite.y);
            CHECK(hurt.bottom() <= sprite.y + sprite.height);
        }
    }
}

TEST(select_frame_loops_and_clamps) {
    const FighterArt& ryu = fighterArt(CharacterId::Ryu);
    PoseInput pose;
    pose.state = FighterState::Idle;
    pose.animationFrame = 8;  // 7 cuadros: vuelve a empezar
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Idle, 1}));
    pose.state = FighterState::Walk;
    pose.animationFrame = 17;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Walk, 1}));
    pose.state = FighterState::Jump;
    pose.animationFrame = 5;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Jump, 0}));
    // Puño y patada se reproducen una vez y mantienen el último cuadro.
    pose.state = FighterState::Punch;
    pose.animationFrame = 2;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Punch, 2}));
    pose.animationFrame = 9;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Punch, 4}));
    pose.state = FighterState::Kick;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Kick, 4}));
}

TEST(select_frame_knockout_uses_third_of_a_second_per_frame) {
    const FighterArt& ryu = fighterArt(CharacterId::Ryu);  // MUERTE 9 cuadros, CAYENDO 4
    PoseInput pose;
    pose.state = FighterState::Knockout;
    pose.stateTime = 0.0;
    pose.knockoutDecidesMatch = true;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Death, 0}));
    pose.stateTime = 0.34;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Death, 1}));
    pose.stateTime = 100.0;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Death, 8}));
    pose.knockoutDecidesMatch = false;
    CHECK((selectFrame(ryu, pose) == SpriteFrame{Clip::Fall, 3}));
    CHECK(near(deathDuration(ryu), 3.0, 1e-9));
}

TEST(select_frame_victory_waits_in_idle_then_celebrates) {
    const FighterArt& moon = fighterArt(CharacterId::Moon);  // VICTORIA 8 cuadros, reposo 1
    PoseInput pose;
    pose.state = FighterState::Victory;
    pose.animationFrame = 3;
    CHECK((selectFrame(moon, pose) == SpriteFrame{Clip::Idle, 0}));
    pose.celebrating = true;
    pose.celebrateTime = 0.35;
    CHECK((selectFrame(moon, pose) == SpriteFrame{Clip::Victory, 3}));
    pose.celebrateTime = 0.85;  // da la vuelta (8 cuadros de 0.1 s)
    CHECK((selectFrame(moon, pose) == SpriteFrame{Clip::Victory, 0}));
}

TEST(presentation_holds_one_hit_frame_for_the_whole_stun) {
    // El azar devuelve 0.0, 0.34, 0.67, 0.99...: con 4 cuadros de golpe eligen 0, 1, 2, 3.
    auto values = make_shared<vector<double>>(vector<double>{0.0, 0.34, 0.67, 0.99});
    auto next = make_shared<size_t>(0);
    RandomSource random = [values, next] { return (*values)[(*next)++ % values->size()]; };

    Fighter victim(CharacterId::Ryu);
    Fighter attacker(CharacterId::Moon);
    victim.reset(600.0, Facing::Right);
    attacker.reset(700.0, Facing::Left);
    FighterPresentation presentation(CharacterId::Ryu, random);

    victim.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    CHECK(victim.state() == FighterState::HitStun);
    presentation.update(kDt, victim, attacker, false);
    CHECK((presentation.frame() == SpriteFrame{Clip::Hit, 0}));

    // Durante el aturdimiento el cuadro no cambia (ni consume azar).
    for (int i = 0; i < 30; ++i) {
        tick(victim, 1);
        presentation.update(kDt, victim, attacker, false);
        CHECK((presentation.frame() == SpriteFrame{Clip::Hit, 0}));
    }
    CHECK(*next == 1);

    // Un segundo golpe reinicia el aturdimiento y elige otro cuadro.
    victim.receiveHit(AttackKind::Kick, 1, constantRandom(0.99));
    presentation.update(kDt, victim, attacker, false);
    CHECK((presentation.frame() == SpriteFrame{Clip::Hit, 1}));

    // Al salir del aturdimiento vuelve a la animación normal.
    tick(victim, 70);
    presentation.update(kDt, victim, attacker, false);
    CHECK(presentation.frame().clip == Clip::Idle);
}

TEST(presentation_winner_idles_until_loser_finished_dying) {
    Fighter winner(CharacterId::Moon);
    Fighter loser(CharacterId::Ryu);  // MUERTE de Ryu: 9 cuadros = 3 s
    winner.reset(700.0, Facing::Left);
    loser.reset(600.0, Facing::Right);
    knockOut(loser);
    winner.celebrate();
    CHECK(loser.state() == FighterState::Knockout);
    CHECK(winner.state() == FighterState::Victory);

    FighterPresentation winnerView(CharacterId::Moon, constantRandom(0.0));
    FighterPresentation loserView(CharacterId::Ryu, constantRandom(0.0));

    // Primer segundo: el perdedor cae (MUERTE) y el ganador sigue en reposo.
    for (int i = 0; i < 60; ++i) {
        tick(winner, 1);
        tick(loser, 1);
        winnerView.update(kDt, winner, loser, true);
        loserView.update(kDt, loser, winner, true);
    }
    CHECK(loserView.frame().clip == Clip::Death);
    CHECK(winnerView.frame().clip == Clip::Idle);

    // Pasados los 3 s de muerte, el ganador celebra y el perdedor se queda en el último cuadro.
    for (int i = 0; i < 150; ++i) {
        tick(winner, 1);
        tick(loser, 1);
        winnerView.update(kDt, winner, loser, true);
        loserView.update(kDt, loser, winner, true);
    }
    CHECK((loserView.frame() == SpriteFrame{Clip::Death, 8}));
    CHECK(winnerView.frame().clip == Clip::Victory);
}

TEST(presentation_knockout_that_does_not_decide_the_match_uses_fall) {
    Fighter loser(CharacterId::Camila);
    Fighter other(CharacterId::Ryu);
    loser.reset(600.0, Facing::Right);
    other.reset(700.0, Facing::Left);
    knockOut(loser);
    FighterPresentation view(CharacterId::Camila, constantRandom(0.0));
    view.update(kDt, loser, other, false);
    CHECK(view.frame().clip == Clip::Fall);
}
