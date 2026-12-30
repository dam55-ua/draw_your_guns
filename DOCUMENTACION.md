# Documentación del Proyecto - Hito 1: Alpha

**Asignatura:** Desarrollo Colaborativo de Aplicaciones (DCA)  
**Proyecto:** *Draw your guns!*  

---

## 1. Game Design Document (GDD) Básico

### 1.1. Visión General y Concepto del Juego
El proyecto consiste en un juego de estrategia en 2D por turnos inspirado en el clásico *Worms*. Los jugadores controlan personajes en un escenario e intentan derrotar a sus oponentes gestionando su posicionamiento, apuntando con precisión y gestionando sus recursos. 

Un elemento diferenciador clave es el **diseño dinámico de armas mediante un lienzo de dibujo en tiempo real** y eventos de mapa progresivos que aumentan la intensidad a medida que avanza la partida.

---

### 1.2. Mecánicas Básicas
El bucle jugable se articula a través de las siguientes mecánicas fundamentales:

* **Movimiento y Física:**
  * **Moverse por el terreno:** Desplazamiento lateral del personaje a lo largo de la superficie del mapa.
  * **Saltar:** Mecánica de salto para superar obstáculos o posicionarse estratégicamente.
* **Sistema de Combate y Armamento:**
  * **Apuntar con arma:** Ajuste del ángulo y la trayectoria de disparo.
  * **Disparar:** Ejecución del ataque con el arma seleccionada.
  * **Recompensa por impacto:** Los jugadores obtienen *créditos* al acertar impactos exitosos sobre los enemigos. Los créditos son de cada equipo y se gastan en recursos limitados y en niveles de potencia (ver 1.3.A).
* **Estructura del Juego:**
  * **Sistema de Rondas/Turnos:** Una *ronda* queda completada cuando todos los jugadores en la partida han consumido su turno correspondiente.

---

### 1.3. Componentes y Sistemas Especiales

#### A. Taller/Editor de Armas Dibujadas
Durante su turno, el jugador puede desplegar un menú emergente para poder elegir el tipo de arma a usar:
* **Armas:**
  * **Granada:** Es el proyectil por defecto. Destruye mapa en mayor medida.
  * **Bazocta:** Es un misil. Destruye mas mapa que la granada
  * **Pistola:** En linea recta se dispara una bala. Deja pequeño impacto en el mapa.
  * **Escopeta:** En angulo de 60º se disparan multiples balas. Destruye igual que pistola.
  * **Francotirador:** Dispara bala de gran daño en linea recta. Destruye hasta cierto punto.
  * **Bate:** A mele, empuja al player enemigo aplicando daño. No destruye mapa.
  * **Jetpack:** No dispara. Mientras se mantiene W/↑ impulsa hacia arriba y gasta combustible (depósito de 0 a 100, compartido por el equipo). Con el depósito vacío se vuelve a la pistola.
* **Equilibrio de juego y economía (sistema de créditos):**
  Las armas no se dibujan, se eligen en la rueda del inventario, así que la idea original de "forma más grande = más daño = más créditos" se sustituye por dos formas de gastar los créditos.
  * **Cartera por equipo:** Cada equipo tiene sus propios créditos (`CreditWallet`). Ambos empiezan con 30 y el saldo nunca puede quedar negativo.
  * **Ganar créditos:** Solo da créditos el daño a jugadores del equipo contrario. Quitar una vida completa da 30 créditos y un impacto parcial, la parte proporcional. El fuego amigo y los eventos de mapa (ataque aéreo, ovni, agua) no dan nada, y los perdigones de la escopeta no cobran más que un único impacto con el mismo daño.
  * **Comprar recursos limitados:** Al hacer clic en la rueda sobre un objeto agotado, si al equipo le llegan los créditos, se compra:
    * **Bazooka:** una unidad por 25 créditos.
    * **Granada:** una unidad por 20 créditos.
    * **Jetpack:** una recarga de 50 de combustible por 15 créditos, sin pasar del depósito lleno (100).
    La rueda muestra el precio de cada objeto comprable y lo atenúa si no hay saldo.
  * **Niveles de potencia:** Antes de disparar, la rueda del ratón elige un nivel del 1 al 3. Cada nivel por encima del 1 aumenta un 25 % el radio de explosión y el daño máximo. El nivel 1 es gratis y el resto cuesta nivel × coste base del arma, que se cobra al disparar. Las armas más potentes cuestan más de mejorar:

    | Arma | Coste base | Nivel 2 | Nivel 3 |
    |---|---|---|---|
    | Pistola | 3 | 6 | 9 |
    | Escopeta | 5 | 10 | 15 |
    | Granada | 6 | 12 | 18 |
    | Francotirador | 8 | 16 | 24 |
    | Bazooka | 10 | 20 | 30 |

    Solo se puede elegir un nivel que se pueda pagar (si se cambia a un arma más cara, el nivel baja solo), el nivel vuelve a 1 al cambiar de turno y no se aplica al jetpack.
  * **Reposición por ronda:** Para que los créditos sigan teniendo sentido, la reposición gratuita es solo un mínimo: cada 5 rondas, la bazooka o la granada que estén a 0 vuelven a 1 (no se acumulan). El combustible del jetpack solo se recupera comprando recargas.
  * **Interfaz:** El HUD muestra los créditos del equipo en turno y, mientras se apunta (salvo con el jetpack), el nivel de potencia elegido y su coste.
#### B. Editor de estructuras.
Durante el turno del jugador este puede desplegar un menú emergente para poder elegir el tipo de estructura a colocar en el mapa.
  * **Suelo:** Linea gruesa que se puede colocar a forma de suelo.
  * **Pared:** Estructura vertical para poder cubrirte de los distintos proyectiles.
  * **Escalera:** Estructura en forma de triangulo rectangulo para poder acceder a lugares dificiles.

#### C. Personalización de Personajes
* Menú de selección previo a la partida (pantalla inicial) para elegir accesorios en la cabeza (gorros, cascos, etc.) y dibujar la cara del personaje.
* La base y figura de los personajes se mantiene uniforme para todos los jugadores.

#### D. Eventos Dinámicos de Mapa
Para evitar partidas estancadas y aportar dinamismo, el escenario evoluciona según el número de ronda actual. Estos se seleccionan en la pantalla antes de iniciar el mapa:
* **Ataque Aéreo (Cada 3 rondas desde la ronda 20: 20, 23, 26...):** Caída masiva de proyectiles tipo racimo/misiles desde la parte superior de la pantalla. No cubren la totalidad del mapa, obligando a buscar cobertura.
* **Subida del Nivel del Mar (A partir de la ronda 17):** Un bloque que representa el agua asciende desde el límite inferior del mapa. La velocidad de ascenso se incrementa de forma exponencial o proporcional con cada nueva ronda transcurrida.
* **UFO Loco (Ronda 6)**: Aparece un UFO que destruye una parte significativa del mapa. Normalmente el centro.  

### 1.4. Configuración del jugador
Desde **CONFIGURACIÓN**, en el menú principal, se ajustan el volumen general, el de la música y el de los efectos, silenciar todo y la pantalla completa. Se guarda al salir de la pantalla con ESC y se carga al arrancar el juego, desde este archivo:

* Windows: `%APPDATA%\draw_your_guns\settings.cfg`
* Linux: `~/.config/draw_your_guns/settings.cfg` (o dentro de `$XDG_CONFIG_HOME`, si está definida, como en el Flatpak)

Si se borra el archivo, el juego vuelve a los valores por defecto.

---

## 2. Estrategia de Gestión de Ramas (Git)

* **Estrategia seleccionada:** GitHub Flow
* **Justificación:** Se ha seleccionado GitHub Flow por ser un flujo de trabajo ligero, ágil y adecuado para un equipo reducido de 3 personas. Al tener un ciclo de desarrollo iterativo basado en entregas cortas, esta estrategia nos permite mantener una rama `develop` siempre estable y desplegable. Cada nueva funcionalidad o corrección se desarrolla en ramas descriptivas derivadas de `develop` (por ejemplo, `feat/player`), integrándose mediante Pull Requests que requieren la revisión y aprobación de al menos un compañero antes del *merge*. Además del uso de la rama main para el código del release más reciente. 

---

## 3. Sistema de Bugtracking Elegido

* **Herramienta elegida:** GitHub Issues
* **Justificación:** Al alojar el proyecto en GitHub, usar GitHub Issues nos permite gestionar incidencias y tareas en la misma plataforma que el código, sin herramientas externas. Cada *issue* se etiqueta por tipo (bug, mejora, tarea), se asigna a quien lo trabaja y se vincula con el Pull Request que lo resuelve mediante referencias automáticas, manteniendo un historial trazable de cada fallo o funcionalidad.
* **Automatización del triaje:** Pretendemos automatizar el triaje de los *issues* con **Jev** (modelo de decisión de TypeSafe, `typesafe/jev-1.13`) accesible a través de la API de Decisions de **OpenRouter**. A diferencia de un modelo de lenguaje genérico, Jev no genera texto sino que responde a preguntas tipadas (elección, sí/no o puntuación) devolviendo la probabilidad asociada, lo que nos permite clasificar cada *issue* entrante (tipo, urgencia, área asignada) y aplicar las etiquetas correspondientes con un umbral de confianza, integrado en un workflow de GitHub Actions. Las decisiones con confianza por debajo del umbral se descartan y quedan para revisión manual, de modo que la automatización funciona como una señal de apoyo al equipo y no como una autoridad que cierre o reasigne incidencias por sí sola.

---

## 4. Librerías Adicionales

* **Raylib:** Utilizada para la gestión de gráficos, físicas básicas y entrada de usuario.
* **[Otras librerías]:** Para la entrega de este `Hito 1` no se han añadido otras librerias.

---

## 5. Compilación

El proyecto se puede compilar con **CMake** (Linux y Windows) o con el **Makefile** (solo Linux). Con CMake no hace falta instalar raylib: si no está en el sistema, se descarga y compila automáticamente (versión 5.5). Los detalles están en `memoria_entregable_3.md`.

### 5.1. Linux

CMake se encarga de raylib, pero no de los paquetes del sistema. Antes de compilar hay que instalar las herramientas y las cabeceras de X11/OpenGL que necesita raylib para compilarse, y Boost.Test para los tests (Ubuntu/Debian):

```bash
sudo apt install cmake g++ git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev libboost-test-dev
```

```bash
cmake -S . -B build
cmake --build build -j
./build/draw_your_guns
```

### 5.2. Windows con Visual Studio 2022

Desde la *Developer PowerShell for VS 2022* (o abriendo la carpeta del proyecto en Visual Studio, que detecta el `CMakeLists.txt`):

```powershell
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release
.\build\Release\draw_your_guns.exe
```

> `-DBUILD_TESTING=OFF` compila solo el juego. Para compilar también los tests hace falta Boost.Test (sección 5.5).

### 5.3. Windows con MinGW (MSYS2)

```powershell
cmake -S . -B build -G Ninja -DBUILD_TESTING=OFF
cmake --build build
.\build\draw_your_guns.exe
```

> Con `-G "MinGW Makefiles"` la compilación falla si la ruta del repositorio tiene acentos u otros caracteres no ASCII (p. ej. `Prácticas`). Ninja no tiene ese problema.

### 5.4. Instalación y empaquetado

* `cmake --install build` instala el juego con la misma estructura que `make install`. El prefijo se indica **al configurar**: `cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/ruta`.
* `make dist` sigue generando el paquete Flatpak (que ahora compila el juego con CMake).
* `make` y `make install` siguen funcionando en Linux. Ojo: `make clean` borra la carpeta `build/`, también la de CMake.
* En Windows, `cmake --install` deja los assets junto al ejecutable (`bin/assets/`), porque el usuario puede instalar el juego en cualquier carpeta y el juego los busca al lado del `.exe`.

#### Paquete .deb (Debian/Ubuntu)

El `.deb` se genera con la carpeta `debian/` y debhelper, que llama a las reglas `clean`, `build` e `install` del Makefile:

| Fichero | Qué contiene |
| --- | --- |
| `debian/control` | Nombre del paquete (`draw-your-guns`: Debian no admite `_`), `Build-Depends`, dependencias de ejecución y descripción. |
| `debian/rules` | `dh` con el Makefile, `PREFIX=/usr` y el ejecutable en `/usr/games` (lo pide la Debian Policy para la sección `games`). |
| `debian/changelog` | Versión del paquete (0.2.0). |
| `debian/copyright` | Licencias: MIT del juego y zlib de raylib (`vendor/`). |
| `debian/source/format` | `3.0 (native)`: el paquete se hace desde el propio repositorio. |

```bash
sudo apt build-dep .          # instala las Build-Depends (debhelper, libgl-dev, libx11-dev)
sudo apt install lintian      # opcional, para revisar el paquete
make deb                      # dpkg-buildpackage -us -uc -b; deja el .deb en la raíz
lintian draw-your-guns_0.2.0_amd64.deb
```

Para inspeccionarlo, instalarlo y desinstalarlo:

```bash
dpkg -I draw-your-guns_0.2.0_amd64.deb     # metadatos y dependencias
dpkg -c draw-your-guns_0.2.0_amd64.deb     # ficheros que contiene
sudo apt install ./draw-your-guns_0.2.0_amd64.deb
draw_your_guns                             # o desde el menú de aplicaciones
sudo apt remove draw-your-guns
```

* `libgl1` se pone a mano en `Depends`: raylib carga OpenGL en tiempo de ejecución (`dlopen`) y `dh_shlibdeps` no lo detecta.
* `lintian` solo avisa de que falta la página de manual (`no-manual-page`).
* **WSL:** no se puede construir desde una carpeta de Windows (`/mnt/c/...`), porque allí todos los ficheros tienen permisos `777` y `dpkg-deb` lo rechaza. Hay que clonar el repositorio dentro de WSL (`git clone ... ~/draw_your_guns`) y ejecutar `make deb` allí.

#### Instalador de Windows (CPack)

Con CMake y Visual Studio 2022 se generan un instalador NSIS y un ZIP portable. El instalador necesita [NSIS](https://nsis.sourceforge.io) (`winget install NSIS.NSIS`); el ZIP no.

```powershell
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release
cd build
cpack -C Release          # o solo uno: cpack -C Release -G ZIP
```

En `build/` quedan `draw_your_guns-0.2.0-win64.exe` (instalador) y `draw_your_guns-0.2.0-win64.zip`. El instalador muestra la licencia, instala por defecto en `C:\Program Files\Draw your guns`, crea un acceso directo en el menú Inicio y aparece en *Aplicaciones instaladas*, desde donde se desinstala. El icono (`windows/es.ua.DrawYourGuns.ico`) se usa en el instalador y en el propio `.exe`.

#### Paquetes en cada release (GitHub Actions)

Al publicar una release, el workflow `release.yml` genera en paralelo el Flatpak, el `.deb` (comprobado con `lintian`) y el instalador y ZIP de Windows, y los adjunta a la release. También se puede lanzar a mano desde la pestaña *Actions* o con `gh workflow run release.yml --ref <rama>`: entonces los paquetes solo quedan como artefactos de la ejecución (GitHub los descarga comprimidos en `.zip`).

### 5.5. Tests

Los tests de `tests/` están escritos con **Boost.Test** y se registran y lanzan con **CTest**. Hay 10, uno por fichero, y cada uno agrupa sus casos (`BOOST_AUTO_TEST_CASE`) en suites. Se definen en `tests/CMakeLists.txt`, con una etiqueta y un `TIMEOUT` cada uno:

| Etiqueta | Tests | Ventana |
| --- | --- | --- |
| `unit` | `round_events`, `credit_wallet`, `death_sequence`, `inventory`, `projectile` | No |
| `integration` | `map_destruction`, `player_terrain_collision`, `airstrike_event`, `ufo_event`, `water_rise_event` | Oculta |

#### Instalar Boost.Test

Hace falta Boost 1.71 o superior. Si no está, CMake falla al configurar, salvo con `-DBUILD_TESTING=OFF`.

* **Linux (Ubuntu/Debian):** `sudo apt install libboost-test-dev` (ya incluido en la sección 5.1).
* **Windows con Visual Studio:** con [vcpkg](https://github.com/microsoft/vcpkg), una sola vez. El triplet `x64-windows-static` usa el runtime estático (`/MT`), igual que el juego.

```powershell
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat -disableMetrics
C:\vcpkg\vcpkg.exe install boost-test:x64-windows-static
```

Después se configura indicando vcpkg. `--fresh` (CMake 3.24 o superior) descarta la configuración anterior: el toolchain solo se aplica la primera vez que se configura una carpeta.

```powershell
cmake --fresh -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build --config Release --parallel
```

#### Ejecutar los tests

`ctest` no compila: después de cambiar algo hay que volver a compilar.

```bash
ctest --test-dir build -C Release --output-on-failure                  # todos
ctest --test-dir build -C Release -L unit --output-on-failure          # solo los unitarios
ctest --test-dir build -C Release -L integration --output-on-failure   # solo los de integración
ctest --test-dir build -C Release -N                                   # listarlos sin ejecutarlos
```

* `-C Release` solo lo necesita Visual Studio, que puede tener varias configuraciones en la misma carpeta (`Release`, `Debug`...). En Linux y con Ninja no afecta.
* `--output-on-failure` muestra la salida del test (la comprobación que ha fallado y sus valores) solo si falla.
* Cada ejecutable admite las opciones de Boost.Test. Por ejemplo, `--run_test=Gasto` ejecuta solo esa suite de `credit_wallet_test` y `--list_content` enumera los casos.
* Los tests `integration` necesitan una pantalla. En un Linux sin ella se lanzan con `xvfb-run -a ctest ...`.
* Para no compilar los tests: `cmake -S . -B build -DBUILD_TESTING=OFF`. Así se generan el Flatpak y los paquetes de Windows, porque los tests no van en ellos.
* La CI (`.github/workflows/build.yml`) ejecuta `ctest` en Linux y en Windows en cada PR a `main` o `develop`. Si un test falla, la CI falla.
* El Makefile no compila los tests.

#### Añadir un test

* Un caso por comportamiento, con estructura preparar / actuar / comprobar, e independiente de los demás: lo común va en una fixture.
* `BOOST_TEST` en general; `BOOST_REQUIRE` solo si no tiene sentido seguir tras el fallo. Los `float` se comparan con `BOOST_CHECK_CLOSE`, o con `BOOST_CHECK_SMALL` si el valor esperado es 0.
* Si necesita ventana, `tests/HiddenWindow.hpp` la abre oculta una vez por ejecutable, y `tests/GameFixture.hpp` crea una partida nueva en cada caso.
* Hay que añadirlo a `tests/CMakeLists.txt` y ponerle etiqueta y `TIMEOUT`.
