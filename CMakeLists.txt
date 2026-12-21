cmake_minimum_required(VERSION 3.26)
project(WorldFight LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)
find_package(SDL3_ttf CONFIG REQUIRED)

enable_testing()

# Pure game rules: standard library only, no SDL (see docs/ARCHITECTURE.md).
add_library(world_fight_core STATIC
    src/core/CharacterSelection.cpp
    src/core/Leaderboard.cpp
    src/core/NameEditor.cpp
    src/core/PlayerSlots.cpp
    src/core/WinStreaks.cpp
    src/core/combat/CharacterCombatData.cpp
    src/core/combat/CombatResolution.cpp
    src/core/combat/Fighter.cpp
    src/core/combat/Match.cpp
    src/core/combat/Random.cpp
    src/core/combat/Round.cpp
    src/core/Roster.cpp
)
target_include_directories(world_fight_core PUBLIC src)
target_compile_options(world_fight_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(world_fight_core_tests
    tests/core/CharacterSelectionTests.cpp
    tests/core/FighterTests.cpp
    tests/core/LeaderboardTests.cpp
    tests/core/MatchTests.cpp
    tests/core/PlayerSlotsTests.cpp
    tests/core/RoundTests.cpp
    tests/core/main.cpp
)
target_link_libraries(world_fight_core_tests PRIVATE world_fight_core)
target_compile_options(world_fight_core_tests PRIVATE -Wall -Wextra -Wpedantic)
if(MINGW)
    target_link_options(world_fight_core_tests PRIVATE -static-libgcc -static-libstdc++)
endif()
add_test(NAME core COMMAND world_fight_core_tests)

# Lógica de animación de ui sin SDL (tablas de cuadros y selección de pose), probada aparte de core.
add_library(world_fight_ui_logic STATIC
    src/ui/CombatHudLogic.cpp
    src/ui/FighterAnimations.cpp
    src/ui/StageLayout.cpp
)
target_include_directories(world_fight_ui_logic PUBLIC src)
target_link_libraries(world_fight_ui_logic PUBLIC world_fight_core)
target_compile_options(world_fight_ui_logic PRIVATE -Wall -Wextra -Wpedantic)

add_executable(world_fight_ui_tests
    tests/ui/CombatHudLogicTests.cpp
    tests/ui/FighterAnimationsTests.cpp
    tests/ui/StageLayoutTests.cpp
    tests/core/main.cpp
)
target_include_directories(world_fight_ui_tests PRIVATE tests/core)
target_link_libraries(world_fight_ui_tests PRIVATE world_fight_ui_logic)
target_compile_options(world_fight_ui_tests PRIVATE -Wall -Wextra -Wpedantic)
if(MINGW)
    target_link_options(world_fight_ui_tests PRIVATE -static-libgcc -static-libstdc++)
endif()
add_test(NAME ui COMMAND world_fight_ui_tests)

# Archivo del ranking: solo std::filesystem + core (sin SDL), probado en un directorio temporal.
add_library(world_fight_infra_store STATIC
    src/infra/LeaderboardStore.cpp
)
target_include_directories(world_fight_infra_store PUBLIC src)
target_link_libraries(world_fight_infra_store PUBLIC world_fight_core)
target_compile_options(world_fight_infra_store PRIVATE -Wall -Wextra -Wpedantic)

add_executable(world_fight_infra_tests
    tests/infra/LeaderboardStoreTests.cpp
    tests/core/main.cpp
)
target_include_directories(world_fight_infra_tests PRIVATE tests/core)
target_link_libraries(world_fight_infra_tests PRIVATE world_fight_infra_store)
target_compile_options(world_fight_infra_tests PRIVATE -Wall -Wextra -Wpedantic)
if(MINGW)
    target_link_options(world_fight_infra_tests PRIVATE -static-libgcc -static-libstdc++)
endif()
add_test(NAME infra COMMAND world_fight_infra_tests)

add_executable(world_fight
    src/main.cpp
    src/app/Game.cpp
    src/app/SceneManager.cpp
    src/infra/AssetRoot.cpp
    src/infra/FontCache.cpp
    src/infra/GamepadManager.cpp
    src/infra/LeaderboardStoreLocation.cpp
    src/infra/Screenshot.cpp
    src/infra/TextLabel.cpp
    src/infra/SdlContext.cpp
    src/infra/TextureCache.cpp
    src/ui/Backdrop.cpp
    src/ui/CharacterArt.cpp
    src/ui/CombatHud.cpp
    src/ui/CombatScene.cpp
    src/ui/CombatStage.cpp
    src/ui/FighterSprite.cpp
    src/ui/InstructionsScene.cpp
    src/ui/LeaderboardScene.cpp
    src/ui/MenuScene.cpp
    src/ui/PlaceholderScene.cpp
    src/ui/SelectorScene.cpp
    src/ui/SpriteSheetScene.cpp
)

target_include_directories(world_fight PRIVATE src)

target_compile_options(world_fight PRIVATE -Wall -Wextra -Wpedantic)

# Link the compiler runtime statically so the exe does not need the MSYS2 PATH for it.
if(MINGW)
    target_link_options(world_fight PRIVATE -static-libgcc -static-libstdc++)
endif()

# Release builds are GUI-subsystem (-mwindows, no console window); Debug keeps the console.
# SDL_main.h (included from main.cpp) provides the entry point for both subsystems.
set_target_properties(world_fight PROPERTIES WIN32_EXECUTABLE "$<CONFIG:Release>")

target_link_libraries(world_fight PRIVATE
    world_fight_infra_store
    world_fight_ui_logic
    world_fight_core
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_ttf::SDL3_ttf
)

# Copy runtime DLLs next to the executable so it runs outside the MSYS2 PATH.
# TARGET_RUNTIME_DLLS is not complete for SDL's imported targets (it only reported
# SDL3_image here), so the SDL DLLs are listed explicitly as well. The helper script
# tolerates an empty list.
if(WIN32)
    add_custom_command(TARGET world_fight POST_BUILD
        COMMAND "${CMAKE_COMMAND}"
            "-DDLLS=$<JOIN:$<TARGET_RUNTIME_DLLS:world_fight>,*>*$<TARGET_FILE:SDL3::SDL3>*$<TARGET_FILE:SDL3_image::SDL3_image>*$<TARGET_FILE:SDL3_ttf::SDL3_ttf>"
            "-DDEST=$<TARGET_FILE_DIR:world_fight>"
            "-DCMAKE_OBJDUMP=${CMAKE_OBJDUMP}"
            -P "${CMAKE_SOURCE_DIR}/cmake/CopyRuntimeDlls.cmake"
        VERBATIM
    )
endif()

# Assets are resolved at runtime as <exe dir>/assets (see infra/AssetRoot). Sync them next
# to the exe after each build; copy_directory_if_different only touches changed files.
# (Symlinks are avoided: they need admin rights / developer mode on Windows.)
add_custom_command(TARGET world_fight POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different
        "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:world_fight>/assets"
    VERBATIM
)
