#include "core/WinStreaks.h"

namespace wf::core {

void WinStreaks::record(const MatchResult& result) {
    const int previous[2] = {streaks_[0], streaks_[1]};
    streaks_[0] = 0;
    streaks_[1] = 0;
    if (result.outcome == MatchOutcome::Winner && result.winner) {
        const int index = *result.winner == Player::One ? 0 : 1;
        streaks_[index] = previous[index] + 1;
    }
}

}  // namespace wf::core
