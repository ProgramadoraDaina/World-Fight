# Copies the DLLs in DLLS (a *-separated list) and all their transitive non-system
# dependencies (freetype, harfbuzz, libpng, ...) into DEST.
# CMAKE_OBJDUMP must be passed with -D (scripts run with -P have no toolchain info).
# '*' is the separator because ';' is split by the build tool and '|' is a pipe for cmd.exe.
string(REPLACE "*" ";" DLLS "${DLLS}")
list(REMOVE_DUPLICATES DLLS)
list(FILTER DLLS EXCLUDE REGEX "^$")

get_filename_component(dll_dir "${DEST}" ABSOLUTE)
set(search_dirs)
foreach(dll IN LISTS DLLS)
    get_filename_component(d "${dll}" DIRECTORY)
    list(APPEND search_dirs "${d}")
endforeach()
list(REMOVE_DUPLICATES search_dirs)

if(DLLS)
    if(CMAKE_OBJDUMP)
        set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL objdump)
        set(CMAKE_GET_RUNTIME_DEPENDENCIES_COMMAND "${CMAKE_OBJDUMP}")
    endif()
    file(GET_RUNTIME_DEPENDENCIES
        LIBRARIES ${DLLS}
        RESOLVED_DEPENDENCIES_VAR resolved
        UNRESOLVED_DEPENDENCIES_VAR unresolved
        DIRECTORIES ${search_dirs}
        PRE_EXCLUDE_REGEXES "^api-ms-" "^ext-ms-"
        POST_EXCLUDE_REGEXES ".*[/\\][Ww][Ii][Nn][Dd][Oo][Ww][Ss][/\\].*")
    foreach(f IN LISTS DLLS resolved)
        file(COPY "${f}" DESTINATION "${DEST}")
    endforeach()
    if(unresolved)
        message(WARNING "Unresolved runtime dependencies: ${unresolved}")
    endif()
endif()
