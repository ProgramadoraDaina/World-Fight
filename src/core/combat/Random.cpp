#include "core/combat/Random.h"

#include <memory>
#include <random>

using namespace std;

namespace wf::core {

RandomSource makeSeededRandom(uint32_t seed) {
    auto engine = make_shared<mt19937>(seed);
    return [engine] { return static_cast<double>((*engine)()) / 4294967296.0; };
}

}  // namespace wf::core
