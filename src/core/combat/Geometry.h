#pragma once

namespace wf::core {

// Rectángulo alineado a los ejes en píxeles lógicos (y crece hacia abajo).
struct Rect {
    double left = 0.0;
    double top = 0.0;
    double width = 0.0;
    double height = 0.0;

    [[nodiscard]] constexpr double right() const { return left + width; }
    [[nodiscard]] constexpr double bottom() const { return top + height; }
    [[nodiscard]] constexpr double centerX() const { return left + width * 0.5; }
};

// Solapamiento estricto: los rectángulos que solo se tocan en un borde no se solapan (comportamiento
// del legado).
[[nodiscard]] constexpr bool overlaps(const Rect& a, const Rect& b) {
    return a.left < b.right() && b.left < a.right() && a.top < b.bottom() && b.top < a.bottom();
}

}  // namespace wf::core
