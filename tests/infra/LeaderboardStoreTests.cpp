#include "TestHarness.h"

#include "core/Leaderboard.h"
#include "infra/LeaderboardStore.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

using namespace std;
using namespace wf::core;
using namespace wf::infra;

namespace {

// Directorio temporal propio de cada caso; se borra al salir.
class TempDir {
public:
    TempDir() {
        static int counter = 0;
        path_ = filesystem::temp_directory_path() / ("wf_store_tests_" + to_string(++counter));
        error_code ec;
        filesystem::remove_all(path_, ec);
        filesystem::create_directories(path_, ec);
    }
    ~TempDir() {
        error_code ec;
        filesystem::remove_all(path_, ec);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    [[nodiscard]] const filesystem::path& path() const { return path_; }

private:
    filesystem::path path_;
};

void writeText(const filesystem::path& path, const string& text) {
    ofstream file(path, ios::binary | ios::trunc);
    file << text;
}

string readText(const filesystem::path& path) {
    ifstream file(path, ios::binary);
    return string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
}

}  // namespace

TEST(store_imports_seed_once_on_first_run) {
    TempDir dir;
    const auto save = dir.path() / "saves" / "leaderboard.dat";
    const auto seed = dir.path() / "legacy.dat";
    writeText(seed, "Ryu;900;2\r\nKen;100;1\r\n");

    LeaderboardStore store(save, seed);
    const Leaderboard first = store.load();
    CHECK(first.entries().size() == 2);
    CHECK(filesystem::exists(save));  // la importación quedó guardada

    // Segunda carga: se lee el archivo de guardado, no la semilla.
    writeText(seed, "Otro;5;1\n");
    const Leaderboard second = store.load();
    CHECK(second.entries().size() == 2);
    CHECK(second.entries()[0].name == "Ryu");
}

TEST(store_existing_file_is_never_overwritten_by_seed) {
    TempDir dir;
    const auto save = dir.path() / "leaderboard.dat";
    const auto seed = dir.path() / "legacy.dat";
    writeText(save, "Mine;7;1\n");
    writeText(seed, "Ryu;900;2\n");

    LeaderboardStore store(save, seed);
    const Leaderboard board = store.load();
    CHECK(board.entries().size() == 1);
    CHECK(board.entries()[0].name == "Mine");
    CHECK(readText(save) == "Mine;7;1\n");
    CHECK(!store.readFailed());
}

TEST(store_missing_seed_gives_empty_board_without_creating_file) {
    TempDir dir;
    const auto save = dir.path() / "leaderboard.dat";
    LeaderboardStore store(save, dir.path() / "no_seed.dat");
    CHECK(store.load().entries().empty());
    CHECK(!filesystem::exists(save));
    CHECK(!store.readFailed());
}

TEST(store_unreadable_existing_file_gives_empty_board_and_blocks_save) {
    TempDir dir;
    // Una carpeta en la ruta del archivo: existe pero no se puede leer como archivo.
    const auto save = dir.path() / "leaderboard.dat";
    filesystem::create_directories(save);
    const auto seed = dir.path() / "legacy.dat";
    writeText(seed, "Ryu;900;2\n");

    LeaderboardStore store(save, seed);
    const Leaderboard board = store.load();
    CHECK(board.entries().empty());  // no se importa la semilla
    CHECK(store.readFailed());
    Leaderboard other;
    other.record("Zed", 5);
    CHECK(!store.save(other));
    CHECK(filesystem::is_directory(save));  // el "archivo" real quedó intacto
}

TEST(store_save_writes_through_temp_and_renames) {
    TempDir dir;
    const auto save = dir.path() / "nested" / "leaderboard.dat";
    LeaderboardStore store(save, dir.path() / "none.dat");
    Leaderboard board;
    board.record("Ryu", 900);
    CHECK(store.save(board));
    CHECK(readText(save) == "Ryu;900;1\n");
    CHECK(!filesystem::exists(dir.path() / "nested" / "leaderboard.dat.tmp"));

    board.record("Ryu", 100);  // sobrescribe un archivo existente
    CHECK(store.save(board));
    CHECK(readText(save) == "Ryu;1000;2\n");
}

TEST(store_save_failure_returns_false) {
    TempDir dir;
    // El directorio padre no se puede crear porque su ruta es un archivo.
    const auto blocker = dir.path() / "blocker";
    writeText(blocker, "x");
    LeaderboardStore store(blocker / "sub" / "leaderboard.dat", dir.path() / "none.dat");
    Leaderboard board;
    board.record("Ryu", 1);
    CHECK(!store.save(board));
}

TEST(store_save_failure_keeps_previous_file) {
    TempDir dir;
    const auto save = dir.path() / "leaderboard.dat";
    writeText(save, "Old;1;1\n");
    // El temporal no se puede crear porque su ruta es un directorio.
    filesystem::create_directories(dir.path() / "leaderboard.dat.tmp");
    LeaderboardStore store(save, dir.path() / "none.dat");
    Leaderboard board;
    board.record("New", 5);
    CHECK(!store.save(board));
    CHECK(readText(save) == "Old;1;1\n");
}
