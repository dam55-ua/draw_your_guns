# Memoria Entregable 3: Proyecto CMake multiplataforma

**Asignatura:** Desarrollo Colaborativo de Aplicaciones 
**Autores:** Daniel Alarcon Mena - Harjot Kaur - Jonathan Villacís Angamarca
**Fecha:** 09/12/2026

---

## 1. Objetivo

Que el juego se pueda compilar y ejecutar tanto en **Linux** como en **Windows** con las órdenes estándar de CMake:

```bash
cmake -S . -B build
cmake --build build
```

Hasta ahora solo se compilaba con el `Makefile`, que enlaza contra `vendor/lib/libraylib.a` (un binario de Linux) y contra `-lGL -lX11 -lrt`, así que no funcionaba en Windows. Además, el empaquetado Flatpak del Entregable 2 tenía que seguir funcionando.

---

## 2. Estructura del proyecto CMake

Partimos de la demo de teoría (`CMakeLists.txt`, `Dependencies.cmake`, `core/` y `app/`), pero **sin reorganizar las carpetas**: el código se queda en `src/` y el `Makefile` sigue funcionando igual.

| Fichero | Contenido |
| :--- | :--- |
| `CMakeLists.txt` | Opciones globales, los dos targets, copia de assets e instalación. |
| `Dependencies.cmake` | Obtención de raylib 5.5. |

### 2.1. Targets

Aun sin mover ficheros, separamos el motor del juego en una biblioteca, como en la demo:

| Target | Tipo | Ficheros |
| :--- | :--- | :--- |
| `libCore` | Biblioteca estática | `src/core/GameState.*`, `src/core/StateMachine.*`, `src/resources/*`, `src/ui/*` |
| `draw_your_guns` | Ejecutable | `src/main.cpp`, los estados del juego (`src/core/*State.*`, `GameTypes.hpp`), `src/entities/*`, `src/map/*` |

Esta separación es posible porque los ficheros del motor solo incluyen raylib, la STL o cabeceras del propio motor.

La visibilidad de cada propiedad sigue lo visto en teoría:

| Propiedad | Visibilidad | Motivo |
| :--- | :--- | :--- |
| Includes de `libCore` (`src/core`, `src/resources`, `src/ui`) | `PUBLIC` | El juego usa sus cabeceras con includes planos (`#include <StateMachine.hpp>`). |
| `raylib` en `libCore` | `PUBLIC` | Las cabeceras del motor incluyen `<raylib.h>`, así que el juego también la necesita. |
| `DATA_DIR` en `libCore` | `PRIVATE` | Solo lo usa `ResourceManager.cpp`. |
| Includes del juego (`src`, `src/entities`, `src/map`) | `PRIVATE` | Solo los usa el ejecutable. `src/` hace falta por los `#include "map/Map.hpp"`. |
| `libCore` en `draw_your_guns` | `PRIVATE` | El ejecutable no se enlaza con nada más. |

Las librerías del sistema (`GL`, `X11`, `m`, `pthread` en Linux; `winmm`, `gdi32`, `opengl32` en Windows) **no se listan a mano**: las aporta el target `raylib`.

Los ficheros se listan explícitamente (sin `file(GLOB)`), así que **al añadir un `.cpp` hay que añadirlo también al `CMakeLists.txt`**. La CI (apartado 7) avisa si se olvida.

### 2.2. Opciones globales

* **C++17** (`CMAKE_CXX_STANDARD 17`, sin extensiones del compilador). Hay que fijarlo explícitamente porque el código usa `std::optional` y `std::clamp` y MSVC no activa C++17 por defecto. `CMAKE_CXX_STANDARD_REQUIRED` se deja en `OFF`, como se indicó en teoría.
* **Release por defecto** si no se indica `CMAKE_BUILD_TYPE` (Visual Studio elige la configuración al compilar).
* **ccache** mediante `CMAKE_CXX_COMPILER_LAUNCHER` (y el de C, para raylib) solo si está instalado, igual que en el Makefile.
* **Avisos:** `-Wall -Wextra` (`/W4` con MSVC), solo en nuestros targets, no en raylib.
* **Runtime estático en Windows:** el `.exe` solo depende de DLL del sistema (ver apartado 8.3).
* **Versión del proyecto:** `0.2.0`, la misma que la última `<release>` del metainfo.

---

## 3. Dependencias: raylib

`Dependencies.cmake` obtiene raylib 5.5 en dos pasos:

1. **`find_package(raylib 5.5)`**: si ya está instalada, se usa esa. Es lo que ocurre dentro del Flatpak (apartado 6).
2. **`FetchContent`** (tag `5.5` del repositorio oficial): si no se encuentra, se descarga y se compila junto al juego. Así no hace falta instalar raylib a mano en ningún sistema.

Ya no se usa `vendor/lib/libraylib.a` en la compilación con CMake.

---

## 4. Assets e instalación

### 4.1. Ejecutar sin instalar

Tras cada compilación, un `add_custom_command(POST_BUILD)` copia `assets/` junto al ejecutable (`$<TARGET_FILE_DIR>`, que en Visual Studio es `build/Release/` o `build/Debug/`). `ResourceManager` busca los assets en el directorio del ejecutable si no los encuentra en `DATA_DIR`, así que el juego arranca desde la carpeta de compilación, se lance desde donde se lance.

### 4.2. `cmake --install`

Equivale a `make install` y produce **exactamente la misma estructura** (comprobado con `diff`):

```
<prefix>/bin/draw_your_guns
<prefix>/share/draw_your_guns/assets/
<prefix>/share/applications/es.ua.DrawYourGuns.desktop
<prefix>/share/metainfo/es.ua.DrawYourGuns.metainfo.xml
<prefix>/share/icons/hicolor/256x256/apps/es.ua.DrawYourGuns.png
```

El `.desktop`, el metainfo y el icono solo se instalan en Linux.

**Importante:** `DATA_DIR` se calcula a partir de `CMAKE_INSTALL_PREFIX` **al configurar**. Por eso el prefijo debe indicarse en ese momento:

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/opt/draw_your_guns
cmake --build build -j
cmake --install build
```

Usar `cmake --install build --prefix /otra/ruta` copia los ficheros, pero el juego seguiría buscando los assets en la ruta configurada. Con el Makefile esto no pasaba porque `make install PREFIX=...` recompila `ResourceManager`.

---

## 5. Compilar

### 5.1. Linux

CMake descarga y compila raylib, pero no puede instalar paquetes del sistema. Hacen falta las herramientas (`cmake`, `g++`, `git` para la descarga) y las cabeceras de X11 y OpenGL, porque raylib se compila desde su código fuente y las incluye. `libboost-test-dev` es para las pruebas (apartado 7.3):

```bash
sudo apt install cmake g++ git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev libboost-test-dev
cmake -S . -B build
cmake --build build -j
./build/draw_your_guns
```

### 5.2. Windows con Visual Studio 2022

Desde la *Developer PowerShell for VS 2022*, o abriendo la carpeta en Visual Studio (detecta el `CMakeLists.txt` y muestra los ficheros ordenados por carpetas gracias a `source_group`):

```powershell
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release
.\build\Release\draw_your_guns.exe
```

`-DBUILD_TESTING=OFF` compila solo el juego. Para compilar también las pruebas en Windows hace falta Boost.Test, que se instala con vcpkg (pasos en `DOCUMENTACION.md`, sección 5.5).

### 5.3. Windows con MinGW (MSYS2)

```powershell
cmake -S . -B build -G Ninja -DBUILD_TESTING=OFF
cmake --build build
.\build\draw_your_guns.exe
```

Para llevar el juego a otro ordenador Windows basta con copiar el `.exe` junto con su carpeta `assets/`.

---

## 6. Flatpak con CMake

`flatpak-builder` **desactiva la red durante la compilación**, así que el `FetchContent` de raylib fallaría dentro del Flatpak. Cambios en el manifiesto `flatpak/es.ua.DrawYourGuns.yml`:

* **Nuevo módulo `raylib`:** se descarga el tarball de la 5.5 (verificado con su `sha256`) antes de compilar, y se compila con `buildsystem: cmake-ninja` como biblioteca estática. Sus cabeceras, `libraylib.a` y los ficheros de CMake/pkg-config se eliminan del paquete final con `cleanup`, porque ya van dentro del ejecutable.
* **Módulo `draw_your_guns`:** pasa de `buildsystem: simple` (que llamaba a `make`) a `buildsystem: cmake-ninja`. `flatpak-builder` configura con `-DCMAKE_INSTALL_PREFIX=/app`, así que `DATA_DIR` sigue siendo `/app/share/draw_your_guns/`. Nuestro `find_package` encuentra la raylib del módulo anterior.

`make dist` y el workflow de release (`release.yml`) **no cambian**: siguen llamando a `flatpak-builder` con el mismo manifiesto. El workflow se lanzó a mano (`workflow_dispatch`) sobre la rama y generó el paquete correctamente.

---

## 7. Integración continua (GitHub Actions)

### 7.1. Cuándo se ejecutan las pruebas

El workflow [build.yml](.github/workflows/build.yml) define tres formas de iniciar la comprobación.

* **Pull request.** Si la rama de destino es `develop` o `main`, las pruebas se lanzan al abrir la PR, al reabrirla y al actualizar su rama de origen con nuevos commits. Se comprueba el resultado de combinar los cambios con la rama de destino antes de integrarlos.
* **Push.** Cada actualización de `develop` o `main`, tanto por un push directo como al fusionar una PR, vuelve a comprobar el estado de la rama actualizada.
* **Ejecución manual.** Desde la pestaña Actions se puede elegir una rama y lanzar el workflow con `workflow_dispatch` incluso sin una PR abierta.

Los push que solo afectan a ficheros Markdown no lanzan el workflow (`paths-ignore: '**.md'`). Las pull requests lo lanzan siempre: así se pueden exigir sus checks para fusionar en `main` sin que una PR solo de documentación se quede bloqueada. Una ejecución nueva para la misma referencia cancela la anterior si sigue en curso.

### 7.2. Ejecución en Linux y Windows

GitHub Actions configura el proyecto con CMake, compila en Release y ejecuta CTest antes de comprobar la instalación. La matriz usa `fail-fast: false` para que un fallo en un sistema no cancele el otro. Si falla una prueba, CTest muestra su salida y el trabajo de ese sistema falla. En Windows también se guarda el ejecutable del juego con sus assets como artefacto.

Las pruebas de eventos, colisiones del jugador y destrucción del mapa abren una ventana oculta con `InitWindow()`. Aunque la ventana no sea visible, raylib necesita crear un contexto OpenGL.

* **Linux (`ubuntu-latest`).** Se instalan `libboost-test-dev`, `xvfb` y `xauth` junto con las dependencias de X11 y OpenGL. El comando `xvfb-run -a ctest --test-dir build -C Release --output-on-failure` ejecuta la suite en una pantalla virtual libre.
* **Windows (`windows-latest`, MSVC).** vcpkg instala `boost-test:x64-windows-static`, compatible con el runtime estático (`/MT`). Se descarga Mesa3D 26.3.2 para x64, se verifica su SHA-256 y se extraen `opengl32.dll` y `libgallium_wgl.dll` junto a los ejecutables en `build/Release`. El paso de pruebas define `GALLIUM_DRIVER=llvmpipe` para renderizar por CPU y ejecuta `ctest --test-dir build -C Release --output-on-failure`.

### 7.3. Pruebas registradas en CTest

Las pruebas están escritas con **Boost.Test**; CTest solo las registra y las lanza. Con `BUILD_TESTING=ON` (valor predeterminado), el `CMakeLists.txt` raíz llama a `enable_testing()` y añade [tests/CMakeLists.txt](tests/CMakeLists.txt), que define las diez pruebas. `ctest --test-dir build -C Release -N` las enumera sin ejecutarlas.

* **Librería enlazada.** `find_package(Boost 1.71 REQUIRED CONFIG COMPONENTS unit_test_framework)` y `Boost::unit_test_framework`, en lugar de la versión header-only.
* **Casos independientes.** Cada comportamiento es un `BOOST_AUTO_TEST_CASE` con su propia fixture, así que un fallo no impide ejecutar el resto. Los `float` se comparan con tolerancia (`BOOST_CHECK_CLOSE` y `BOOST_CHECK_SMALL`).
* **Ventana oculta.** [HiddenWindow.hpp](tests/HiddenWindow.hpp) la abre una vez por ejecutable y [GameFixture.hpp](tests/GameFixture.hpp) crea una partida nueva para cada caso.
* **Etiquetas y límite de tiempo.** `ctest -L unit` y `ctest -L integration` ejecutan cada grupo por separado. El `TIMEOUT` es de 60 s para las unitarias y de 120 s para las de integración.

Antes eran programas con `main()` y `assert`, que obligaban a compilar con `-UNDEBUG` para que comprobaran algo en Release. Con Boost.Test ya no hace falta.

| Prueba | Etiqueta | Qué comprueba |
| :--- | :--- | :--- |
| `round_events` | `unit` | Avance de turnos y rondas, jugadores eliminados y activación de eventos. |
| `death_sequence` | `unit` | Orden y duración de las fases de muerte por ahogamiento o explosión. |
| `credit_wallet` | `unit` | Saldos por equipo, gastos, coste de potencia y créditos por daño. |
| `inventory` | `unit` | Consumo y reposición de munición, independencia de equipos y límites de combustible. |
| `projectile` | `unit` | Trayectoria con gravedad, rebotes, reposo, mecha, desactivación y relanzamiento. |
| `map_destruction` | `integration` | Destrucción circular del terreno, impactos solapados y detección de suelo y colisiones tras la explosión. |
| `player_terrain_collision` | `integration` | Movimiento, aterrizaje y colisiones con bordes y techos al caer, saltar o usar el jetpack. |
| `airstrike_event` | `integration` | Rondas de activación, aviso, fin del ataque aéreo y detección del agua. |
| `ufo_event` | `integration` | Activación del ovni en la ronda prevista, destrucción del terreno con el rayo y finalización tras actualizar y dibujar el evento. |
| `water_rise_event` | `integration` | Inicio, subida progresiva del agua y límites del nivel. |

---

## 8. Problemas encontrados y soluciones

### 8.1. `cmake --install` instalaba también raylib

raylib trae sus propias reglas `install()`, así que al instalar el juego se copiaban también `raylib.h`, `libraylib.a` y sus ficheros de CMake y pkg-config, que pueden pisar otra raylib instalada en el sistema. **Solución:** `FetchContent_Declare(... EXCLUDE_FROM_ALL)`. Esta opción existe desde CMake 3.28, así que solo se aplica en esas versiones.

### 8.2. raylib estática encontrada con `find_package` no enlazaba

El `raylib-config.cmake` que instala raylib solo añade sus dependencias (`GL`, `X11`, `m`, `pthread`…) si se activa `raylib_USE_STATIC_LIBS`; sin ella, el enlace dentro del Flatpak fallaría. **Solución:** `set(raylib_USE_STATIC_LIBS ON)` antes del `find_package`.

### 8.3. El `.exe` dependía de DLL que no vienen con Windows

* **MSVC:** dependía de `MSVCP140.dll` y `VCRUNTIME140.dll` (*Visual C++ Redistributable*). **Solución:** `CMAKE_MSVC_RUNTIME_LIBRARY` con el runtime estático (`/MT`), definido antes de raylib para que todo use el mismo runtime (si no, error `LNK2038`).
* **MinGW:** dependía de `libstdc++-6.dll`, `libgcc_s_seh-1.dll` y `libwinpthread-1.dll`, que solo existen si MSYS2 está en el `PATH`. **Solución:** enlazar con `-static`.

En ambos casos el `.exe` solo depende de DLL del sistema (`KERNEL32`, `USER32`, `GDI32`, `WINMM`, `SHELL32`).

### 8.4. MinGW con Makefiles y rutas con acentos

Con `-G "MinGW Makefiles"` (y también con el `make` de MSYS2) la compilación fallaba porque la ruta del repositorio contiene `Prácticas`: la `á` no llega correctamente al compilador y no encuentra los ficheros. No es un problema de nuestro CMake, sino de esas herramientas. **Solución:** usar el generador **Ninja** (viene con Visual Studio), o clonar el repositorio en una ruta sin acentos. En Linux y con Visual Studio no ocurre.

### 8.5. raylib se instalaba en `lib64/` dentro del Flatpak

El `cleanup` del módulo `raylib` borraba `/lib/...`, pero raylib se instalaba en `/app/lib64/`, así que sus ficheros acababan en el paquete. **Solución:** `-DCMAKE_INSTALL_LIBDIR=lib` en el módulo. El `.flatpak` pasó de 16,9 MB a 12,8 MB.

### 8.6. Convivencia con el Makefile

Ambos sistemas pueden usar la carpeta `build/` sin pisarse los ficheros, pero `make clean` la borra entera, incluida la configuración de CMake. Además, una carpeta de compilación configurada desde WSL no sirve desde Windows (y al revés), porque CMake guarda la ruta absoluta del proyecto: cada sistema necesita la suya.

---

## 9. Pruebas realizadas

| Sistema | Compilador / generador | Compila | Arranca y encuentra los assets | Instala |
| :--- | :--- | :---: | :---: | :---: |
| Ubuntu 24.04 (WSL) | GCC 13, Unix Makefiles, CMake 3.28 | ✅ | ✅ (desde `build/` y desde la instalación) | ✅ igual que `make install` |
| Windows 11 | MSVC (Visual Studio 2022), CMake 3.30 | ✅ Release y Debug | ✅ | ✅ |
| Windows 11 | MinGW GCC 10.3 (MSYS2), Ninja | ✅ | ✅ (también sin MSYS2 en el `PATH`) | — |
| Flatpak (SDK 25.08) | `cmake-ninja` | ✅ `make dist` | ✅ dentro del sandbox | ✅ |
| GitHub Actions | `release.yml` lanzado a mano | ✅ genera el `.flatpak` | — | — |
| GitHub Actions | `build.yml` en `ubuntu-latest` | ✅ (1 min) | — | ✅ |
| GitHub Actions | `build.yml` en `windows-latest` (MSVC) | ✅ (1 min 16 s) | — | ✅ (y artefacto con el `.exe`) |
