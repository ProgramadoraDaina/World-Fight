#include "ui/CharacterArt.h"

using namespace wf::core;

namespace wf::ui {

// Los valores provienen del constructor del Selector legado (seleccion.cpp:40-55 y 97-101).
const PortraitArt& portraitArt(CharacterId id) {
    static constexpr PortraitArt kRyu{"ryu estatico.png", 55, 40, 425, 425, 0.23F, 0.23F};
    static constexpr PortraitArt kJoseph{"joseph.png", 12, 0, 140, 148, 0.65F, 0.65F};
    static constexpr PortraitArt kCamila{"camila estatico.png", 82, 5, 192, 192, 0.51F, 0.5F};
    static constexpr PortraitArt kMoon{"Moon estatico.png", 72, 5, 188, 192, 0.48F, 0.5F};
    switch (id) {
        case CharacterId::Ryu: return kRyu;
        case CharacterId::Joseph: return kJoseph;
        case CharacterId::Camila: return kCamila;
        case CharacterId::Moon: return kMoon;
    }
    return kRyu;
}

}  // namespace wf::ui
