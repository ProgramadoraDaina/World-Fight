#include "TestHarness.h"

#include "core/Leaderboard.h"
#include "core/NameEditor.h"
#include "core/WinStreaks.h"

#include <limits>
#include <string>

using namespace std;
using namespace wf::core;

TEST(leaderboard_parses_legacy_file_with_crlf) {
    // Contenido real de leaderboard.dat del legado (CRLF, sin ordenar).
    const Leaderboard board = Leaderboard::parse(
        "Daina;84000;10\r\nPaloma;12800;1\r\nShouni;12500;1\r\nRyu;9500;1\r\nTati;8400;1\r\n");
    CHECK(board.entries().size() == 5);
    CHECK(board.entries()[0].name == "Daina");
    CHECK(board.entries()[0].points == 84000);
    CHECK(board.entries()[0].wins == 10);
    CHECK(board.entries()[4].name == "Tati");
}

TEST(leaderboard_skips_malformed_lines) {
    const Leaderboard board = Leaderboard::parse(
        "ok;100;1\n"
        "sin separadores\n"
        "solo;uno\n"
        "x;abc;1\n"
        "y;10;z\n"
        "z;-5;1\n"
        "w;5;-1\n"
        "extra;1;2;3\n"
        ";10;1\n"
        "demasiado largo;10;1\n"
        "   ;10;1\n"
        "x;99999999999;1\n"
        "\n"
        "bien;50;2");
    CHECK(board.entries().size() == 2);
    CHECK(board.entries()[0].name == "ok");
    CHECK(board.entries()[1].name == "bien");
    CHECK(board.entries()[1].wins == 2);
}

TEST(leaderboard_sorts_on_load_by_points_then_wins) {
    const Leaderboard board = Leaderboard::parse("a;10;1\nb;30;1\nc;10;5\nd;20;9\n");
    CHECK(board.entries()[0].name == "b");
    CHECK(board.entries()[1].name == "d");
    CHECK(board.entries()[2].name == "c");  // empata con "a" en puntos, más victorias
    CHECK(board.entries()[3].name == "a");
}

TEST(leaderboard_sort_is_stable_for_full_ties) {
    const Leaderboard board = Leaderboard::parse("a;10;1\nb;10;1\nc;10;1\n");
    CHECK(board.entries()[0].name == "a");
    CHECK(board.entries()[1].name == "b");
    CHECK(board.entries()[2].name == "c");
}

TEST(leaderboard_merges_duplicate_names_on_load) {
    const Leaderboard board = Leaderboard::parse("a;10;1\nb;5;1\na;7;2\n");
    CHECK(board.entries().size() == 2);
    CHECK(board.entries()[0].name == "a");
    CHECK(board.entries()[0].points == 17);
    CHECK(board.entries()[0].wins == 3);
}

TEST(leaderboard_record_accumulates_points_and_wins_per_name) {
    Leaderboard board;
    CHECK(board.record("Daina", 1000));
    CHECK(board.record("Daina", 500));
    CHECK(board.entries().size() == 1);
    CHECK(board.entries()[0].points == 1500);
    CHECK(board.entries()[0].wins == 2);
}

TEST(leaderboard_record_resorts) {
    Leaderboard board = Leaderboard::parse("a;100;1\nb;50;1\n");
    CHECK(board.record("b", 80));
    CHECK(board.entries()[0].name == "b");
    CHECK(board.entries()[0].points == 130);
}

TEST(leaderboard_record_rejects_invalid_input) {
    Leaderboard board;
    CHECK(!board.record("", 10));
    CHECK(!board.record("a;b", 10));
    CHECK(!board.record("demasiado!", 10));  // 10 caracteres
    CHECK(!board.record("   ", 10));
    CHECK(!board.record("ok", -1));
    CHECK(board.entries().empty());
}

TEST(leaderboard_totals_saturate) {
    Leaderboard board = Leaderboard::parse("a;2147483647;1\n");
    CHECK(board.record("a", 10));
    CHECK(board.entries()[0].points == numeric_limits<int>::max());
}

TEST(leaderboard_serialize_round_trips) {
    Leaderboard board;
    board.record("Ryu", 900);
    board.record("Moon", 1200);
    board.record("Ryu", 400);
    const string text = board.serialize();
    CHECK(text == "Ryu;1300;2\nMoon;1200;1\n");
    const Leaderboard again = Leaderboard::parse(text);
    CHECK(again.serialize() == text);
}

TEST(leaderboard_top_limits_rows) {
    Leaderboard board;
    for (int i = 0; i < 15; ++i) board.record("p" + to_string(i), i + 1);
    CHECK(board.top(kLeaderboardRows).size() == 10);
    CHECK(board.top(kLeaderboardRows)[0].name == "p14");
    Leaderboard small;
    small.record("a", 1);
    CHECK(small.top(kLeaderboardRows).size() == 1);
}

TEST(leaderboard_name_validation) {
    CHECK(isValidName("Daina"));
    CHECK(isValidName("12345678"));
    CHECK(isValidName("a b"));
    CHECK(!isValidName("123456789"));
    CHECK(!isValidName(""));
    CHECK(!isValidName("a;b"));
    CHECK(!isValidName("tab\t"));
    CHECK(!isValidName("ñandú"));
}

TEST(leaderboard_names_are_trimmed) {
    CHECK(trimName("  Bob  ") == "Bob");
    CHECK(trimName("a b") == "a b");
    CHECK(trimName("   ").empty());
    CHECK(!isValidName(" Bob"));
    CHECK(!isValidName("Bob "));
    Leaderboard board;
    CHECK(board.record("Bob ", 10));
    CHECK(board.record(" Bob", 5));
    CHECK(board.entries().size() == 1);
    CHECK(board.entries()[0].name == "Bob");
    CHECK(board.entries()[0].points == 15);
    CHECK(board.entries()[0].wins == 2);
}

TEST(leaderboard_parse_trims_and_merges_names) {
    const Leaderboard board = Leaderboard::parse("Bob ;10;1\n Bob;5;1\nBob;1;1\n");
    CHECK(board.entries().size() == 1);
    CHECK(board.entries()[0].name == "Bob");
    CHECK(board.entries()[0].points == 16);
    CHECK(board.entries()[0].wins == 3);
}

TEST(name_editor_trims_edge_spaces) {
    NameEditor editor;
    editor.insert("Bob  ");
    CHECK(editor.text() == "Bob  ");
    CHECK(editor.trimmed() == "Bob");
    CHECK(editor.valid());
    NameEditor blank;
    blank.insert("   ");
    CHECK(!blank.valid());
}

TEST(name_editor_filters_and_limits_length) {
    NameEditor editor;
    CHECK(editor.insert("Dai;na"));
    CHECK(editor.text() == "Daina");
    CHECK(editor.insert("123456"));
    CHECK(editor.text() == "Daina123");  // se corta en 8
    CHECK(!editor.insert("x"));
}

TEST(name_editor_drops_non_ascii_bytes) {
    NameEditor editor;
    editor.insert("a\xC3\xB1" "b");  // "añb" en UTF-8
    CHECK(editor.text() == "ab");
}

TEST(name_editor_erase) {
    NameEditor editor;
    CHECK(!editor.erase());
    editor.insert("ab");
    CHECK(editor.erase());
    CHECK(editor.text() == "a");
    CHECK(editor.valid());
    CHECK(editor.erase());
    CHECK(!editor.valid());
}

TEST(streaks_winner_grows_loser_resets) {
    WinStreaks streaks;
    MatchResult p1Wins;
    p1Wins.winner = Player::One;
    MatchResult p2Wins;
    p2Wins.winner = Player::Two;

    streaks.record(p1Wins);
    streaks.record(p1Wins);
    CHECK(streaks.current(Player::One) == 2);
    CHECK(streaks.current(Player::Two) == 0);
    streaks.record(p2Wins);
    CHECK(streaks.current(Player::One) == 0);
    CHECK(streaks.current(Player::Two) == 1);
}

TEST(streaks_both_lose_breaks_both) {
    WinStreaks streaks;
    MatchResult p1Wins;
    p1Wins.winner = Player::One;
    streaks.record(p1Wins);
    MatchResult none;
    none.outcome = MatchOutcome::BothLose;
    streaks.record(none);
    CHECK(streaks.current(Player::One) == 0);
    CHECK(streaks.current(Player::Two) == 0);
}
