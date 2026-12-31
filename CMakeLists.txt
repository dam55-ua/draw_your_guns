# CMakeLists.txt raíz de Draw your guns!
#
# Cómo compilar (Linux y Windows):
#   1) Tener CMake (>= 3.15) y un build system (make, ninja, Visual Studio...).
#      Los tests necesitan Boost.Test (sin él: -DBUILD_TESTING=OFF en el paso 2).
#   2) Configurar:   cmake -S . -B build
#   3) Compilar:     cmake --build build -j
#   4) Tests:        ctest --test-dir build -C Release --output-on-failure
#
# El Makefile se conserva: ambos sistemas de compilación conviven.

cmake_minimum_required(VERSION 3.15)

# Versión: la misma que la última <release> del metainfo (flatpak/*.metainfo.xml)
project(draw_your_guns VERSION 0.2.0 LANGUAGES C CXX)

# Estándar de C++: C++17 explícito (se usa <optional>; MSVC no lo activa por defecto)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED OFF)  # pide C++17, pero no lo exige al configurar (indicado en teoría)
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
# En Windows el usuario elige la carpeta al instalar, así que no hay una ruta
# fija: los assets van junto al .exe (ver la instalación más abajo) y
# ResourceManager los encuentra con GetApplicationDirectory(). DATA_DIR vacío.
if(WIN32)
    set(DYG_DATA_DIR "")
endif()

# MSVC: runtime de C/C++ estático (/MT, /MTd en Debug) para que el .exe no
# dependa de MSVCP140.dll ni VCRUNTIME140.dll (Visual C++ Redistributable).
# Va antes de raylib para que todo use el mismo runtime (si no, error LNK2038).
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Dependencias (raylib). Debe ir ANTES de los targets que la usan.
include(Dependencies.cmake)

# Avisos del compilador (equivalente al -Wall -Wextra del Makefile).
# Se aplican solo a nuestros targets, no a raylib.
function(dyg_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# libCore: biblioteca estática con el motor (estado base, máquina de estados,
# gestor de recursos y componentes de UI). Solo depende de raylib y la STL.
# Los ficheros se quedan en src/; no se reorganiza la estructura.
# ---------------------------------------------------------------------------
# Las cabeceras no hacen falta para compilar, pero así aparecen en los IDEs.
set(CORE_SOURCES
    src/core/GameState.cpp
    src/core/GameState.hpp
    src/core/StateMachine.cpp
    src/core/StateMachine.hpp
    src/resources/AudioManager.cpp
    src/resources/AudioManager.hpp
    src/resources/ResourceManager.cpp
    src/resources/ResourceManager.hpp
    src/resources/Settings.cpp
    src/resources/Settings.hpp
    src/ui/MenuBackground.hpp
    src/ui/MenuButton.cpp
    src/ui/MenuButton.hpp
    src/ui/UILayout.cpp
    src/ui/UILayout.hpp
    src/resources/I18N.cpp
    src/resources/I18N.hpp
)

add_library(libCore STATIC ${CORE_SOURCES})

# PUBLIC: quien enlace con libCore hereda estos includes (el código usa
# includes planos como <StateMachine.hpp>, igual que con los -I del Makefile).
target_include_directories(libCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/resources
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
    ${Intl_INCLUDE_DIRS}
)

# PUBLIC: las cabeceras de libCore incluyen <raylib.h>, así que quien use
# libCore también necesita raylib (y sus librerías del sistema: GL, X11,
# winmm, gdi32...). El target raylib las arrastra solo.
target_link_libraries(libCore PUBLIC raylib)

if(Intl_LIBRARIES)
    target_link_libraries(libCore PUBLIC ${Intl_LIBRARIES})
endif()

# En Windows libintl se enlaza de forma estática (vcpkg, runtime /MT).
if(WIN32)
    target_compile_definitions(libCore PUBLIC LIBINTL_STATIC)
endif()

# PRIVATE: solo ResourceManager.cpp usa DATA_DIR (ruta de los assets instalados).
target_compile_definitions(libCore PRIVATE DATA_DIR="${DYG_DATA_DIR}")

dyg_set_warnings(libCore)

# ---------------------------------------------------------------------------
# draw_your_guns: ejecutable con el juego (estados, entidades y mapa).
# ---------------------------------------------------------------------------
set(GAME_SOURCES
    src/main.cpp
    src/core/GameTypes.hpp
    src/core/AccessorySelectionState.cpp
    src/core/AccessorySelectionState.hpp
    src/core/DeathSequence.cpp
    src/core/DeathSequence.hpp
    src/core/EventSelectionState.cpp
    src/core/EventSelectionState.hpp
    src/core/GameOverState.cpp
    src/core/GameOverState.hpp
    src/core/HowToPlayState.cpp
    src/core/HowToPlayState.hpp
    src/core/MainGameState.cpp
    src/core/MainGameState.hpp
    src/core/MainMenuState.cpp
    src/core/MainMenuState.hpp
    src/core/MapEvent.hpp
    src/core/UfoEvent.cpp
    src/core/UfoEvent.hpp
    src/core/WaterRiseEvent.cpp
    src/core/WaterRiseEvent.hpp
    src/core/AirstrikeEvent.cpp
    src/core/AirstrikeEvent.hpp
    src/core/CreditWallet.hpp
    src/core/PauseState.cpp
    src/core/PauseState.hpp
    src/core/RoundTracker.hpp
    src/core/SettingsState.cpp
    src/core/SettingsState.hpp
    src/entities/Accessory.hpp
    src/entities/Explosion.cpp
    src/entities/Explosion.hpp
    src/entities/Gravestone.cpp
    src/entities/Gravestone.hpp
    src/entities/Inventory.cpp
    src/entities/Inventory.hpp
    src/entities/Player.cpp
    src/entities/Player.hpp
    src/entities/Projectile.cpp
    src/entities/Projectile.hpp
    src/entities/Weapon.cpp
    src/entities/Weapon.hpp
    src/entities/Structure.cpp
    src/entities/Structure.hpp
    src/map/Map.cpp
    src/map/Map.hpp
    src/map/Segment.cpp
    src/map/Segment.hpp
    src/map/SpawnBase.cpp
    src/map/SpawnBase.hpp
    src/map/TerrainProfile.cpp
    src/map/TerrainProfile.hpp
    src/ui/StructureMenu.cpp
    src/ui/StructureMenu.hpp
)

add_executable(${APP_NAME} ${GAME_SOURCES})

# Icono del .exe en Windows (fichero de recursos con el .ico)
if(WIN32)
    target_sources(${APP_NAME} PRIVATE windows/draw_your_guns.rc)
endif()

# PRIVATE: solo el juego usa estos includes. src/ hace falta por los
# #include "map/Map.hpp"; src/core ya llega desde libCore.
target_include_directories(${APP_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/entities
    ${CMAKE_CURRENT_SOURCE_DIR}/src/map
)

# raylib llega a través de libCore (PUBLIC), no hace falta repetirla.
target_link_libraries(${APP_NAME} PRIVATE libCore)

dyg_set_warnings(${APP_NAME})

# MinGW: enlaza estáticamente su runtime para que el .exe no dependa de
# libgcc_s_seh-1.dll, libstdc++-6.dll ni libwinpthread-1.dll (solo existen si
# MSYS2 está en el PATH). Las DLL del sistema (GDI32, WINMM...) siguen siendo
# dinámicas. Para MSVC se hace con CMAKE_MSVC_RUNTIME_LIBRARY (más arriba).
if(MINGW)
    target_link_options(${APP_NAME} PRIVATE -static)
endif()

# Mostrar los ficheros ordenados por carpetas en los IDEs (Visual Studio...)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" PREFIX "src"
             FILES ${CORE_SOURCES} ${GAME_SOURCES})

# ---------------------------------------------------------------------------
# Assets: se copian junto al ejecutable tras cada compilación, para poder
# lanzarlo desde build/ (ResourceManager los busca en el directorio del
# ejecutable si no están en DATA_DIR). $<TARGET_FILE_DIR> apunta a la carpeta
# real del .exe también en Visual Studio (build/Release, build/Debug...).
# ---------------------------------------------------------------------------
set(ASSETS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/assets)
add_custom_command(TARGET ${APP_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${ASSETS_DIR} $<TARGET_FILE_DIR:${APP_NAME}>/assets
    COMMENT "Copiando assets junto al ejecutable"
)

# ---------------------------------------------------------------------------
# Traducciones: compila po/<locale>.po a
# build/locale/<locale>/LC_MESSAGES/draw_your_guns.mo
# (CMake crea las carpetas y llama a msgfmt --check por ti)
# ---------------------------------------------------------------------------
set(PO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/po)
set(MO_ROOT ${CMAKE_CURRENT_BINARY_DIR}/locale)
set(MO_FILES "")

foreach(lang IN ITEMS es_ES en_US)
    set(po_file ${PO_DIR}/${lang}.po)
    set(mo_file ${MO_ROOT}/${lang}/LC_MESSAGES/${APP_NAME}.mo)

    add_custom_command(
        OUTPUT ${mo_file}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${MO_ROOT}/${lang}/LC_MESSAGES
        COMMAND ${GETTEXT_MSGFMT_EXECUTABLE} --check -o ${mo_file} ${po_file}
        DEPENDS ${po_file}
        COMMENT "Compilando traducción ${lang}"
        VERBATIM
    )
    list(APPEND MO_FILES ${mo_file})
endforeach()

add_custom_target(translations ALL DEPENDS ${MO_FILES})
add_dependencies(${APP_NAME} translations)
if(CMAKE_CONFIGURATION_TYPES)
    add_custom_command(TARGET ${APP_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${APP_NAME}>/locale
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${MO_ROOT} $<TARGET_FILE_DIR:${APP_NAME}>/locale
    )
endif()

# ---------------------------------------------------------------------------
# Instalación (equivale a 'make install'):
#   cmake --install build --prefix /usr/local
# Estructura resultante (igual que la del Makefile):
#   <prefix>/bin/draw_your_guns
#   <prefix>/share/draw_your_guns/assets/
#   <prefix>/share/applications/es.ua.DrawYourGuns.desktop
#   <prefix>/share/metainfo/es.ua.DrawYourGuns.metainfo.xml
#   <prefix>/share/icons/hicolor/256x256/apps/es.ua.DrawYourGuns.png
# En Windows los assets van junto al ejecutable: <prefix>/bin/assets/
# ---------------------------------------------------------------------------
install(TARGETS ${APP_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(WIN32)
    install(DIRECTORY ${ASSETS_DIR} DESTINATION ${CMAKE_INSTALL_BINDIR})
else()
    install(DIRECTORY ${ASSETS_DIR}
            DESTINATION ${CMAKE_INSTALL_DATADIR}/${APP_NAME})
endif()

#TRADUCCIÓN

foreach(lang IN ITEMS es_ES en_US)
    if(WIN32)
        install(FILES ${MO_ROOT}/${lang}/LC_MESSAGES/${APP_NAME}.mo
                DESTINATION ${CMAKE_INSTALL_BINDIR}/assets/locales/${lang}/LC_MESSAGES)
    else()
        install(FILES ${MO_ROOT}/${lang}/LC_MESSAGES/${APP_NAME}.mo
                DESTINATION ${CMAKE_INSTALL_DATADIR}/${APP_NAME}/assets/locales/${lang}/LC_MESSAGES)
    endif()
endforeach()

# Integración con el escritorio: solo tiene sentido en Linux (freedesktop)
if(UNIX AND NOT APPLE)
    set(FLATPAK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/flatpak)
    install(FILES ${FLATPAK_DIR}/${APP_ID}.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES ${FLATPAK_DIR}/${APP_ID}.metainfo.xml
            DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES ${FLATPAK_DIR}/${APP_ID}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)
endif()

# ---------------------------------------------------------------------------
# Empaquetado para Windows con CPack (empaqueta lo que instalan las reglas de
# arriba). Tras compilar en Release:
#   cd build && cpack -C Release
# Genera en build/:
#   draw_your_guns-<versión>-win64.exe   instalador NSIS (necesita NSIS instalado)
#   draw_your_guns-<versión>-win64.zip   versión portable
# En Linux el .deb se genera con debian/ y 'make deb' (ver DOCUMENTACION.md).
# ---------------------------------------------------------------------------
if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
    set(CPACK_PACKAGE_NAME ${APP_NAME})
    set(CPACK_PACKAGE_VENDOR "Draw your guns! team (DCA, Universidad de Alicante)")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
        "Juego de artillería 2D por turnos con terreno destructible")
    set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/dam55-ua/draw_your_guns")
    set(CPACK_PACKAGE_FILE_NAME "${APP_NAME}-${PROJECT_VERSION}-win64")
    set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE)
    # Carpeta por defecto: C:\Program Files\Draw your guns
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "Draw your guns")
    # Acceso directo en el menú Inicio: bin\draw_your_guns.exe -> "Draw your guns!"
    set(CPACK_PACKAGE_EXECUTABLES ${APP_NAME} "Draw your guns!")

    # Opciones del instalador NSIS
    set(WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/windows/${APP_ID}.ico)
    set(CPACK_NSIS_DISPLAY_NAME "Draw your guns!")
    set(CPACK_NSIS_PACKAGE_NAME "Draw your guns!")
    set(CPACK_NSIS_MUI_ICON ${WINDOWS_ICON})
    set(CPACK_NSIS_MUI_UNIICON ${WINDOWS_ICON})
    # Icono en "Aplicaciones instaladas" de Windows
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\${APP_NAME}.exe")
    set(CPACK_NSIS_URL_INFO_ABOUT ${CPACK_PACKAGE_HOMEPAGE_URL})
    # Si ya hay una versión instalada, ofrece desinstalarla antes
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)

    include(CPack)
endif()

# ---------------------------------------------------------------------------
# Tests: se definen en tests/CMakeLists.txt, se registran en CTest y se
# ejecutan con
#   ctest --test-dir build -C Release --output-on-failure
# Se desactivan con -DBUILD_TESTING=OFF (p. ej. en el Flatpak).
# No se instalan: 'cmake --install' solo instala el juego.
# ---------------------------------------------------------------------------
option(BUILD_TESTING "Compilar los tests" ON)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
