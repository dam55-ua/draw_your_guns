# Dependencias del proyecto: raylib 5.5
#
# 1) Primero se busca una raylib ya instalada (find_package). Es lo que pasa
#    dentro del Flatpak, donde flatpak-builder compila sin red y raylib llega
#    como módulo previo del manifiesto.
# 2) Si no se encuentra, se descarga y compila con FetchContent.

include(FetchContent)

set(FETCHCONTENT_QUIET OFF)

# raylib se instala como biblioteca estática (libraylib.a). Con esta opción,
# su raylib-config.cmake añade también las librerías de las que depende
# (GL, X11, m, pthread...), que vienen en el Libs.private de su pkg-config.
set(raylib_USE_STATIC_LIBS ON)
find_package(raylib 5.5 QUIET)

if(NOT raylib_FOUND)
    message(STATUS "Raylib no encontrada, descargando...")
    # No necesitamos compilar los ejemplos ni los juegos de raylib
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    # EXCLUDE_FROM_ALL evita que 'cmake --install' instale también raylib
    # (cabeceras, libraylib.a, pkgconfig...). Solo existe desde CMake 3.28;
    # con versiones anteriores se ignora y raylib se instala junto al juego.
    set(RAYLIB_FETCH_OPTIONS "")
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
        set(RAYLIB_FETCH_OPTIONS EXCLUDE_FROM_ALL)
    endif()
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5            # tag real del repo
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE      # muestra el progreso de la descarga
        ${RAYLIB_FETCH_OPTIONS}
    )
    FetchContent_MakeAvailable(raylib)   # descarga y compila raylib
    message(STATUS "Raylib incluida")
else()
    message(STATUS "Raylib encontrada en el sistema")
endif()

# GNU gettext: cabeceras/librería libintl (gettext) y herramientas (msgfmt/msgmerge)
find_package(Intl REQUIRED)
find_package(Gettext REQUIRED)
