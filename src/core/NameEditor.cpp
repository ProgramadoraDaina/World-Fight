#include "core/NameEditor.h"

#include "core/Leaderboard.h"

using namespace std;

namespace wf::core {

bool NameEditor::insert(string_view text) {
    bool changed = false;
    for (const char c : text) {
        if (text_.size() >= kMaxNameLength) {
            break;
        }
        if (isAcceptedNameChar(c)) {
            text_ += c;
            changed = true;
        }
    }
    return changed;
}

bool NameEditor::erase() {
    if (text_.empty()) {
        return false;
    }
    text_.pop_back();
    return true;
}

string_view NameEditor::trimmed() const {
    return trimName(text_);
}

bool NameEditor::valid() const {
    return isValidName(trimmed());
}

}  // namespace wf::core
