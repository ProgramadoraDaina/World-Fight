#pragma once

#include "core/Leaderboard.h"

#include <filesystem>

namespace wf::infra {

// Lee y escribe el ranking en disco. El archivo vive en `saves/` junto al ejecutable, fuera de
// `assets/` (el build sincroniza assets/ y pisaría los puntajes). Si el archivo todavía no existe se
// importa una sola vez el `leaderboard.dat` del legado, que viaja como semilla dentro de assets.
class LeaderboardStore {
public:
    LeaderboardStore(std::filesystem::path saveFile, std::filesystem::path legacySeed);

    // $WF_SAVE_ROOT si está definida (override de desarrollo, como WF_ASSET_ROOT), si no
    // <directorio del ejecutable>/saves. La semilla es <assetRoot>/data/legacy_leaderboard.dat.
    static LeaderboardStore forGame(const std::filesystem::path& assetRoot);

    // Nunca lanza. Las líneas malas se descartan. Si el archivo de guardado NO existe, importa la
    // semilla y la guarda para no repetir la importación. Si existe pero no se puede leer, devuelve un
    // ranking vacío y bloquea save() (ver readFailed) para no pisar el archivo real.
    [[nodiscard]] core::Leaderboard load();
    // Escribe a un temporal y lo renombra encima del archivo. Devuelve false si falla o si la última
    // lectura del archivo existente falló.
    [[nodiscard]] bool save(const core::Leaderboard& board) const;

    [[nodiscard]] const std::filesystem::path& saveFile() const { return saveFile_; }
    // true si el último load() encontró el archivo pero no pudo leerlo.
    [[nodiscard]] bool readFailed() const { return readFailed_; }

private:
    std::filesystem::path saveFile_;
    std::filesystem::path legacySeed_;
    bool readFailed_ = false;
};

}  // namespace wf::infra
