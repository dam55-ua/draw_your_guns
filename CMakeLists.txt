# CMakeLists.txt raíz de Draw your guns!
#
# Cómo compilar (Linux y Windows):
#   1) Tener CMake (>= 3.15) y un build system (make, ninja, Visual Studio...).
#   2) Configurar:   cmake -S . -B build
#   3) Compilar:     cmake --build build -j
#
# El Makefile se conserva: ambos sistemas de compilación conviven.

cmake_minimum_required(VERSION 3.15)

# Versión: la misma que la última <release> del metainfo (flatpak/*.metainfo.xml)
project(draw_your_guns VERSION 0.2.0 LANGUAGES C CXX)

# Estándar de C++: C++17 explícito (se usa <optional>; MSVC no lo activa por defecto)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED OFF)  # no falla si el compilador no soporta C++17
set(CMAKE_CXX_EXTENSIONS OFF)         # sin extensiones del compilador (gnu++17)

# Build type por defecto (si no se indica con -DCMAKE_BUILD_TYPE=...).
# Los generadores multiconfiguración (Visual Studio) lo eligen al compilar.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilación" FORCE)
endif()

# Usa ccache solo si está instalado (igual que en el Makefile)
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_C_COMPILER_LAUNCHER ${CCACHE_PROGRAM})    # raylib está en C
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

# Rutas de instalación estándar (CMAKE_INSTALL_BINDIR, CMAKE_INSTALL_DATADIR...)
include(GNUInstallDirs)
set(APP_NAME draw_your_guns)
set(APP_ID es.ua.DrawYourGuns)
# Ruta absoluta de los assets una vez instalado (la usa ResourceManager como DATA_DIR).
# Equivale a $(PREFIX)/share/draw_your_guns/ del Makefile.
set(DYG_DATA_DIR "${CMAKE_INSTALL_FULL_DATADIR}/${APP_NAME}/")

# Dependencias (raylib). Debe ir ANTES de los targets que la usan.
include(Dependencies.cmake)

# Targets (libCore y draw_your_guns): se añaden en el siguiente paso.
