# Memoria Entregable 2: Empaquetado con Flatpak

**Asignatura:** Desarrollo Colaborativo de Aplicaciones 
**Autores:** Daniel Alarcon Mena - Harjot Kaur - Jonathan Villacís Angamarca
**Fecha:** 09/12/2026

---

## 1. Objetivo

Distribuir *Draw your guns!* como un paquete Flatpak (`es.ua.DrawYourGuns`) que se pueda instalar y ejecutar en cualquier distribución Linux sin compilar el juego ni instalar sus dependencias a mano. El paquete se genera con una sola orden: `make dist`.

---

## 2. Cambios en el proyecto

### 2.1. Ruta configurable de los assets

Antes, el juego cargaba los assets con rutas relativas al directorio actual, así que solo funcionaba si se lanzaba desde la raíz del repositorio. Dentro de Flatpak los ficheros se instalan en `/app/share/draw_your_guns/`, por lo que `ResourceManager` ahora busca la carpeta `assets` en este orden:

1. `DATA_DIR`: ruta de instalación, definida al compilar con `-DDATA_DIR=\"$(PREFIX)/share/draw_your_guns/\"`.
2. El directorio del ejecutable (`GetApplicationDirectory()`), para ejecutar desde el repositorio.
3. El directorio actual (comportamiento antiguo).

Si cambia `PREFIX`, el Makefile recompila `ResourceManager.o` automáticamente gracias a un fichero *stamp* (`build/prefix.stamp`).

### 2.2. Nuevas reglas del Makefile

| Regla | Qué hace |
| :--- | :--- |
| `make install` | Instala el binario, los assets, el `.desktop`, el metainfo y el icono en `$(DESTDIR)$(PREFIX)` (por defecto `/usr/local`), siguiendo los GNU Coding Standards. |
| `make uninstall` | Elimina todo lo instalado por `make install`. |
| `make dist` | Construye el Flatpak con `flatpak-builder` y lo exporta a un único fichero instalable, `draw_your_guns.flatpak`. |
| `make clean` | Además del binario y los objetos, borra los restos del empaquetado (`build-flatpak/`, `repo/`, `.flatpak-builder/` y el `.flatpak`). |

Además, `ccache` solo se usa si está instalado (`CCACHE := $(shell command -v ccache)`), para que el Makefile funcione también en máquinas que no lo tengan.

### 2.3. Ficheros de empaquetado (`flatpak/`)

| Fichero | Contenido |
| :--- | :--- |
| `es.ua.DrawYourGuns.yml` | Manifiesto de Flatpak: runtime, permisos y cómo compilar el juego. |
| `es.ua.DrawYourGuns.desktop` | Entrada para el menú de aplicaciones del escritorio. |
| `es.ua.DrawYourGuns.metainfo.xml` | Metadatos AppStream (descripción, categorías, controles, clasificación por edades y versiones). |
| `es.ua.DrawYourGuns.png` | Icono de 256×256. |

---

## 3. El manifiesto

* **Runtime:** `org.freedesktop.Platform` 25.08, y para compilar `org.freedesktop.Sdk` 25.08. raylib va ya compilada en `vendor/`, así que no hace falta ningún módulo extra.
* **Compilación:** `buildsystem: simple`, que reutiliza nuestro propio Makefile:
  ```yaml
  build-commands:
    - make -j${FLATPAK_BUILDER_N_JOBS} PREFIX=${FLATPAK_DEST}
    - make install PREFIX=${FLATPAK_DEST}
  ```
* **Fuentes:** el propio repositorio (`type: dir`), excluyendo los restos de compilación (`build`, `game`, `build-flatpak`, `repo`, `.flatpak-builder`, el `.flatpak`).
* **Permisos (`finish-args`):** solo los imprescindibles:

| Permiso | Motivo |
| :--- | :--- |
| `--socket=x11` | Abrir la ventana (raylib usa X11; en Wayland funciona a través de XWayland). |
| `--share=ipc` | Memoria compartida de X11 (MIT-SHM), necesaria para un buen rendimiento. |
| `--device=dri` | Aceleración gráfica OpenGL. |
| `--socket=pulseaudio` | Sonido. |

El juego no tiene acceso a la red ni a los ficheros del usuario.

> **Nota:** en el Entregable 3 el manifiesto pasó a compilar el juego con CMake (`buildsystem: cmake-ninja`) y raylib se añadió como módulo propio en lugar de usar la de `vendor/`. Ver `memoria_entregable_3.md`, apartado 6.

En el metainfo se indica que el juego necesita ratón para apuntar (`<requires><control>pointing</control></requires>`) y que admite teclado y ratón.

---

## 4. Construir el paquete

### 4.1. Preparación (una sola vez por máquina)

```bash
> sudo apt install flatpak flatpak-builder
> flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
> flatpak install --user flathub org.freedesktop.Platform//25.08 org.freedesktop.Sdk//25.08
```

El runtime y el SDK ocupan bastante (varios cientos de MB), pero solo se descargan la primera vez.

### 4.2. Construcción

Desde la raíz del repositorio:

```bash
make dist
```

Se genera el fichero `draw_your_guns.flatpak`.

---

## 5. Instalar y ejecutar

```bash
flatpak install --user draw_your_guns.flatpak
flatpak run es.ua.DrawYourGuns
```

El juego aparece también en el menú de aplicaciones del escritorio. Para desinstalarlo:

```bash
flatpak uninstall --user es.ua.DrawYourGuns
```

Para instalar el `.flatpak` ya generado (sin compilar) basta con añadir Flathub e instalar el runtime `org.freedesktop.Platform//25.08`; el SDK solo hace falta para construir.

---

## 6. Generación automática en cada release (GitHub Actions)

El workflow `.github/workflows/release.yml` construye el Flatpak y lo adjunta a la release sin intervención manual.

* **Disparadores:** `release: types: [published]` y `workflow_dispatch` (para lanzarlo a mano desde la pestaña *Actions* y probarlo sin crear una release).
* **Pasos (runner `ubuntu-24.04`):**
  1. `actions/checkout` del repositorio.
  2. Instalación de `flatpak` y `flatpak-builder` con `apt`.
  3. Instalación del runtime y el SDK `org.freedesktop.*//25.08` desde Flathub. La carpeta `~/.local/share/flatpak` se guarda con `actions/cache`, así que solo se descargan la primera vez.
  4. `make dist`: se reutiliza la misma regla que en local, por lo que el paquete de la release es idéntico al que construye cualquier miembro del equipo.
  5. El fichero se renombra con la versión (`draw_your_guns-<tag>.flatpak`; con el SHA del commit si se lanza a mano).
  6. Se guarda como artefacto del workflow y, si viene de una release, se sube como *asset* con `gh release upload --clobber`.
* **Permisos:** `contents: write`, el mínimo para adjuntar ficheros a una release usando el `GITHUB_TOKEN` del propio workflow (no hace falta ningún secreto adicional).

Para publicar una nueva versión basta con crear la release en GitHub (*Releases → Draft a new release*, con una etiqueta como `v1.0.0`). Unos minutos después el `.flatpak` aparece entre los ficheros de la release.

---

## 7. Problemas encontrados y soluciones

### 7.1. Compilar desde WSL sobre el disco de Windows (`/mnt/c`)

Al ejecutar `make dist` desde WSL con el proyecto en una carpeta de Windows aparecieron dos errores:

1. `fusermount3: mounting over filesystem type 0x01021997 is forbidden`. `flatpak-builder` usa `rofiles-fuse` para proteger los ficheros durante la build, y no puede montarse sobre el sistema de ficheros con el que WSL expone el disco de Windows (9p). **Solución:** añadimos `--disable-rofiles-fuse` a la regla `dist`; la build sale igual.
2. `eu-strip: while creating '.../draw_your_guns.debug': No such file or directory`. Al separar los símbolos de depuración, `eu-strip` no consigue crear el fichero en `/mnt/c`. **Solución:** compilar en el disco propio de WSL (`~`):
   ```bash
   git clone https://github.com/dam55-ua/draw_your_guns.git ~/draw_your_guns
   cd ~/draw_your_guns && make dist
   ```

Si el repositorio ya se clona dentro de WSL no hace falta hacer nada especial. Además, la build en `~` es bastante más rápida que en `/mnt/c`.

### 7.2. Home en red (ordenadores de laboratorio)

Si el directorio personal está en un disco de red (NFS), pueden aparecer errores parecidos. En ese caso se compila en `/tmp`, que siempre es local:

```bash
cp -r ~/draw_your_guns /tmp/ && cd /tmp/draw_your_guns && make dist
```

### 7.3. Ejecutar en WSL

Para que `flatpak run` abra la ventana desde WSL hace falta WSLg, que viene incluido en Windows 11.
