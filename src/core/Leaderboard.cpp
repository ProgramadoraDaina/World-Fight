#include "core/Leaderboard.h"

#include <algorithm>
#include <charconv>
#include <limits>
#include <system_error>

using namespace std;

namespace wf::core {

namespace {

constexpr int kIntMax = numeric_limits<int>::max();

int saturatingAdd(int a, int b) {
    return a > kIntMax - b ? kIntMax : a + b;
}

// Entero no negativo que ocupa todo el texto.
optional<int> parseCount(string_view text) {
    int value = 0;
    const auto [end, ec] = from_chars(text.data(), text.data() + text.size(), value);
    if (text.empty() || ec != errc{} || end != text.data() + text.size() || value < 0) {
        return nullopt;
    }
    return value;
}

}  // namespace

bool isAcceptedNameChar(char c) noexcept {
    return c >= 0x20 && c <= 0x7E && c != ';';
}

string_view trimName(string_view name) noexcept {
    const size_t begin = name.find_first_not_of(' ');
    if (begin == string_view::npos) {
        return {};
    }
    return name.substr(begin, name.find_last_not_of(' ') - begin + 1);
}

bool isValidName(string_view name) noexcept {
    if (name.empty() || name.size() > kMaxNameLength || !ranges::all_of(name, isAcceptedNameChar)) {
        return false;
    }
    return name.front() != ' ' && name.back() != ' ';
}

optional<LeaderboardEntry> parseLeaderboardLine(string_view line) {
    if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }
    const size_t first = line.find(';');
    if (first == string_view::npos) {
        return nullopt;
    }
    const size_t second = line.find(';', first + 1);
    if (second == string_view::npos) {
        return nullopt;
    }
    const string_view name = trimName(line.substr(0, first));
    const auto points = parseCount(line.substr(first + 1, second - first - 1));
    const auto wins = parseCount(line.substr(second + 1));  // un tercer ';' hace fallar el número
    if (!isValidName(name) || !points || !wins) {
        return nullopt;
    }
    return LeaderboardEntry{string(name), *points, *wins};
}

Leaderboard Leaderboard::parse(string_view text) {
    Leaderboard board;
    while (!text.empty()) {
        const size_t end = text.find('\n');
        const string_view line = text.substr(0, end);
        text.remove_prefix(end == string_view::npos ? text.size() : end + 1);

        const auto entry = parseLeaderboardLine(line);
        if (!entry) {
            continue;
        }
        const auto same = ranges::find(board.entries_, entry->name, &LeaderboardEntry::name);
        if (same == board.entries_.end()) {
            board.entries_.push_back(*entry);
        } else {
            same->points = saturatingAdd(same->points, entry->points);
            same->wins = saturatingAdd(same->wins, entry->wins);
        }
    }
    board.sortEntries();
    return board;
}

string Leaderboard::serialize() const {
    string text;
    for (const LeaderboardEntry& entry : entries_) {
        text += entry.name + ';' + to_string(entry.points) + ';' + to_string(entry.wins) + '\n';
    }
    return text;
}

bool Leaderboard::record(string_view name, int points) {
    name = trimName(name);
    if (!isValidName(name) || points < 0) {
        return false;
    }
    auto found = ranges::find(entries_, name, &LeaderboardEntry::name);
    if (found == entries_.end()) {
        entries_.push_back(LeaderboardEntry{string(name), 0, 0});
        found = entries_.end() - 1;
    }
    found->points = saturatingAdd(found->points, points);
    found->wins = saturatingAdd(found->wins, 1);
    sortEntries();
    return true;
}

span<const LeaderboardEntry> Leaderboard::top(size_t count) const {
    return span<const LeaderboardEntry>(entries_).first(min(count, entries_.size()));
}

void Leaderboard::sortEntries() {
    stable_sort(entries_.begin(), entries_.end(), [](const LeaderboardEntry& a, const LeaderboardEntry& b) {
        return a.points != b.points ? a.points > b.points : a.wins > b.wins;
    });
}

}  // namespace wf::core
