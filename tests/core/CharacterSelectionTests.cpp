#include "TestHarness.h"

#include "core/CharacterSelection.h"
#include "core/Roster.h"

#include <set>

using namespace std;
using namespace wf::core;

TEST(roster_has_unique_ids_and_names) {
    set<int> ids;
    set<string_view> names;
    for (const CharacterInfo& info : roster()) {
        ids.insert(static_cast<int>(info.id));
        names.insert(info.displayName);
        CHECK(!info.displayName.empty());
        CHECK(&characterInfo(info.id) == &info);
    }
    CHECK(roster().size() == 4);
    CHECK(ids.size() == roster().size());
    CHECK(names.size() == roster().size());
}

TEST(starts_empty_and_not_ready) {
    CharacterSelection selection;
    CHECK(!selection.pickOf(Player::One).has_value());
    CHECK(!selection.pickOf(Player::Two).has_value());
    CHECK(!selection.isReady());
    CHECK(!selection.matchup().has_value());
}

TEST(ready_only_when_both_players_picked) {
    CharacterSelection selection;
    selection.pick(Player::One, CharacterId::Ryu);
    CHECK(!selection.isReady());
    selection.pick(Player::Two, CharacterId::Moon);
    CHECK(selection.isReady());
    const auto matchup = selection.matchup();
    CHECK(matchup.has_value());
    CHECK(matchup->player1 == CharacterId::Ryu);
    CHECK(matchup->player2 == CharacterId::Moon);
}

TEST(player_two_alone_is_not_ready) {
    CharacterSelection selection;
    selection.pick(Player::Two, CharacterId::Camila);
    CHECK(!selection.isReady());
    CHECK(!selection.pickOf(Player::One).has_value());
}

TEST(repick_replaces_previous_pick_and_keeps_readiness) {
    CharacterSelection selection;
    selection.pick(Player::One, CharacterId::Ryu);
    selection.pick(Player::Two, CharacterId::Joseph);
    selection.pick(Player::One, CharacterId::Camila);
    CHECK(selection.pickOf(Player::One) == CharacterId::Camila);
    CHECK(selection.pickOf(Player::Two) == CharacterId::Joseph);
    CHECK(selection.isReady());
}

TEST(both_players_may_pick_the_same_character) {
    CharacterSelection selection;
    selection.pick(Player::One, CharacterId::Moon);
    selection.pick(Player::Two, CharacterId::Moon);
    CHECK(selection.isReady());
    CHECK(selection.pickOf(Player::One) == selection.pickOf(Player::Two));
    CHECK(selection.matchup()->player1 == CharacterId::Moon);
    CHECK(selection.matchup()->player2 == CharacterId::Moon);
}

TEST(first_move_picks_starting_from_the_first_character) {
    CharacterSelection selection;
    selection.move(Player::One, 0, 0);
    CHECK(selection.pickOf(Player::One) == CharacterId::Ryu);

    CharacterSelection other;
    other.move(Player::Two, 1, 0);
    CHECK(other.pickOf(Player::Two) == CharacterId::Joseph);
    CHECK(!other.pickOf(Player::One).has_value());
}

TEST(move_follows_the_two_by_two_grid) {
    CharacterSelection selection;
    selection.pick(Player::One, CharacterId::Ryu);
    selection.move(Player::One, 1, 0);
    CHECK(selection.pickOf(Player::One) == CharacterId::Joseph);
    selection.move(Player::One, 0, 1);
    CHECK(selection.pickOf(Player::One) == CharacterId::Moon);
    selection.move(Player::One, -1, 0);
    CHECK(selection.pickOf(Player::One) == CharacterId::Camila);
    selection.move(Player::One, 0, -1);
    CHECK(selection.pickOf(Player::One) == CharacterId::Ryu);
}

TEST(move_is_clamped_at_the_grid_edges) {
    CharacterSelection selection;
    selection.pick(Player::Two, CharacterId::Ryu);
    selection.move(Player::Two, -1, 0);
    selection.move(Player::Two, 0, -1);
    CHECK(selection.pickOf(Player::Two) == CharacterId::Ryu);

    selection.pick(Player::Two, CharacterId::Moon);
    selection.move(Player::Two, 1, 0);
    selection.move(Player::Two, 0, 1);
    CHECK(selection.pickOf(Player::Two) == CharacterId::Moon);
}

TEST(players_move_independently) {
    CharacterSelection selection;
    selection.pick(Player::One, CharacterId::Ryu);
    selection.pick(Player::Two, CharacterId::Ryu);
    selection.move(Player::Two, 1, 1);
    CHECK(selection.pickOf(Player::One) == CharacterId::Ryu);
    CHECK(selection.pickOf(Player::Two) == CharacterId::Moon);
}
