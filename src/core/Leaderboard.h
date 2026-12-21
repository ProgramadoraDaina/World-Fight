#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace wf::core {

// Largo máximo del nombre que se escribe en el ranking (igual que el legado).
inline constexpr std::size_t kMaxNameLength = 8;
// Filas que muestra la pantalla del ranking.
inline constexpr std::size_t kLeaderboardRows = 10;

struct LeaderboardEntry {
    std::string name;
    int points = 0;
    int wins = 0;
};

// Caracteres aceptados en un nombre: ASCII imprimible, sin ';' (separador del archivo).
[[nodiscard]] bool isAcceptedNameChar(char c) noexcept;
// Quita los espacios de los extremos ("Bob " y "Bob" son el mismo jugador).
[[nodiscard]] std::string_view trimName(std::string_view name) noexcept;
// Nombre válido (ya recortado): de 1 a kMaxNameLength caracteres aceptados, sin espacios en los
// extremos y con al menos un carácter que no sea espacio.
[[nodiscard]] bool isValidName(std::string_view name) noexcept;

// Ranking de jugadores. Los puntos se acumulan por nombre (como el legado) y cada guardado suma una
// victoria. Siempre está ordenado: más puntos primero, luego más victorias y, si siguen empatados,
// el orden previo (estable). Sin SDL ni archivos: el texto lo lee y escribe infra.
//
// Formato de texto: una línea `nombre;puntos;victorias` por jugador (LF o CRLF).
class Leaderboard {
public:
    // Lee el texto completo. Las líneas mal formadas se descartan (el `stoi` del legado se caía con
    // ellas); los nombres repetidos se fusionan sumando puntos y victorias; el resultado se ordena.
    [[nodiscard]] static Leaderboard parse(std::string_view text);

    // Una línea por jugador, terminada en '\n'.
    [[nodiscard]] std::string serialize() const;

    // Suma `points` y una victoria al jugador (lo crea si no existe). El nombre se recorta antes
    // (espacios de los extremos). Devuelve false, sin cambiar nada, si el nombre no es válido o los puntos son negativos. Los totales saturan en INT_MAX.
    bool record(std::string_view name, int points);

    [[nodiscard]] std::span<const LeaderboardEntry> entries() const { return entries_; }
    // Las primeras `count` filas (menos si hay menos jugadores).
    [[nodiscard]] std::span<const LeaderboardEntry> top(std::size_t count) const;

private:
    void sortEntries();

    std::vector<LeaderboardEntry> entries_;
};

// Interpreta una línea `nombre;puntos;victorias`; nullopt si está mal formada.
[[nodiscard]] std::optional<LeaderboardEntry> parseLeaderboardLine(std::string_view line);

}  // namespace wf::core
