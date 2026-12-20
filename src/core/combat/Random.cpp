#include "core/combat/Random.h"

#include <memory>
#include <random>

namespace wf::core {

RandomSource makeSeededRandom(std::uint32_t seed) {
    auto engine = std::make_shared<std::mt19937>(seed);
    return [engine] { return static_cast<double>((*engine)()) / 4294967296.0; };
}

}  // namespace wf::core
