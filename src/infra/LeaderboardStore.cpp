#include "infra/LeaderboardStore.h"

#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <system_error>
#include <utility>

using namespace std;
using namespace wf::core;

namespace wf::infra {

namespace {

optional<string> readFile(const filesystem::path& path) {
    ifstream file(path, ios::binary);
    if (!file) {
        return nullopt;
    }
    string text{istreambuf_iterator<char>(file), istreambuf_iterator<char>()};
    if (file.bad()) {  // p. ej. la ruta es un directorio: abre pero no se puede leer
        return nullopt;
    }
    return optional<string>(move(text));
}

}  // namespace

LeaderboardStore::LeaderboardStore(filesystem::path saveFile, filesystem::path legacySeed)
    : saveFile_(move(saveFile)), legacySeed_(move(legacySeed)) {}

Leaderboard LeaderboardStore::load() {
    readFailed_ = false;
    error_code ec;
    const bool present = filesystem::exists(saveFile_, ec);
    if (ec || present) {
        // El archivo existe (o no se pudo comprobar): nunca se lo reemplaza por la semilla. Si no se
        // puede leer, se devuelve un ranking vacío y save() queda bloqueado para no pisarlo.
        if (const auto text = readFile(saveFile_)) {
            return Leaderboard::parse(*text);
        }
        readFailed_ = true;
        return Leaderboard{};
    }
    // Primera ejecución (el archivo no existe): se importa el ranking del legado una sola vez.
    const auto seed = readFile(legacySeed_);
    const Leaderboard imported = Leaderboard::parse(seed.value_or(string{}));
    if (seed) {
        (void)save(imported);
    }
    return imported;
}

bool LeaderboardStore::save(const Leaderboard& board) const {
    if (readFailed_) {
        return false;
    }
    error_code ec;
    filesystem::create_directories(saveFile_.parent_path(), ec);
    if (ec) {
        return false;
    }
    filesystem::path temp = saveFile_;
    temp += ".tmp";
    {
        ofstream file(temp, ios::binary | ios::trunc);
        file << board.serialize();
        file.flush();
        if (!file) {
            return false;
        }
    }
    filesystem::rename(temp, saveFile_, ec);
    if (ec) {
        filesystem::remove(temp, ec);
        return false;
    }
    return true;
}

}  // namespace wf::infra
