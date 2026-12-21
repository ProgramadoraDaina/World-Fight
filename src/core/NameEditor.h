#pragma once

#include <string>
#include <string_view>

namespace wf::core {

// Texto del nombre que se escribe en el ranking. Filtra lo que se pega o se teclea: solo entran
// caracteres aceptados (ver isAcceptedNameChar) y hasta kMaxNameLength. Sin SDL.
class NameEditor {
public:
    // Agrega los caracteres aceptados de `text` (UTF-8: los bytes no ASCII se descartan) hasta llenar
    // el nombre. Devuelve true si cambió algo.
    bool insert(std::string_view text);
    // Borra el último carácter. Devuelve true si había algo que borrar.
    bool erase();

    [[nodiscard]] const std::string& text() const { return text_; }
    // Nombre sin espacios en los extremos: lo que realmente se guarda.
    [[nodiscard]] std::string_view trimmed() const;
    [[nodiscard]] bool valid() const;

private:
    std::string text_;
};

}  // namespace wf::core
