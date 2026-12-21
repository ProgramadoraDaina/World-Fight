#pragma once

#include <filesystem>

namespace wf::infra {

// Convierte una cadena UTF-8 de SDL en ruta (funciona con directorios no ASCII).
std::filesystem::path pathFromUtf8(const char* text);

// Directorio con los assets del juego: $WF_ASSET_ROOT si está definida (override de desarrollo),
// si no <directorio del ejecutable>/assets. Lanza std::runtime_error si no existe.
// Requiere que SDL sea utilizable para SDL_GetBasePath (no hace falta SDL_Init).
std::filesystem::path resolveAssetRoot();

}  // namespace wf::infra
