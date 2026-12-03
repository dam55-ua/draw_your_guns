# Dependencias del proyecto: raylib 5.5
#
# 1) Primero se busca una raylib ya instalada (find_package). Es lo que pasa
#    dentro del Flatpak, donde flatpak-builder compila sin red y raylib llega
#    como módulo previo del manifiesto.
# 2) Si no se encuentra, se descarga y compila con FetchContent.

include(FetchContent)

set(FETCHCONTENT_QUIET OFF)

find_package(raylib 5.5 QUIET)

if(NOT raylib_FOUND)
    message(STATUS "Raylib no encontrada, descargando...")
    # No necesitamos compilar los ejemplos ni los juegos de raylib
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5            # tag real del repo
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE      # muestra el progreso de la descarga
    )
    FetchContent_MakeAvailable(raylib)   # descarga y compila raylib
    message(STATUS "Raylib incluida")
else()
    message(STATUS "Raylib encontrada en el sistema")
endif()
