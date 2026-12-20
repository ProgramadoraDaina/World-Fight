#pragma once

#include <cstdint>
#include <functional>

namespace wf::core {

// Fuente de números uniformes en [0, 1). Se inyecta para que los tests sean deterministas y el
// juego pueda sembrarla.
using RandomSource = std::function<double()>;

// Generador determinista (mt19937). Las copias de la función devuelta comparten un único estado.
[[nodiscard]] RandomSource makeSeededRandom(std::uint32_t seed);

}  // namespace wf::core
