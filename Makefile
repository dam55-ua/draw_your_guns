# Makefile con regla build y dependencias automáticas (-MMD -MP)
# Compila por ficheros: cada .cpp genera su .o y su .d en build/
#
# Reglas:
#   make / make build        Compila el juego.
#   make install             Instala en $(DESTDIR)$(PREFIX) (por defecto /usr/local).
#   make uninstall           Elimina lo instalado por 'make install'.
#   make dist                Genera el paquete Flatpak ($(BUNDLE)).
#   make deb                 Genera el paquete .deb (Debian/Ubuntu) a partir de debian/.
#   make clean              Borra binario, objetos y restos del empaquetado.

TARGET := game
BUILD := build
SRC_DIR := src

# Instalación (GNU Coding Standards): PREFIX y DESTDIR se pueden sobrescribir.
PREFIX ?= /usr/local
DESTDIR ?=
BINDIR := $(PREFIX)/bin
DATADIR := $(PREFIX)/share/draw_your_guns
APP_NAME := draw_your_guns

# Empaquetado Flatpak
APP_ID := es.ua.DrawYourGuns
FLATPAK_DIR := flatpak
MANIFEST := $(FLATPAK_DIR)/$(APP_ID).yml
FLATPAK_BUILD := build-flatpak
FLATPAK_REPO := repo
BUNDLE := $(APP_NAME).flatpak

# Empaquetado .deb: el nombre del paquete Debian no admite '_' (ver debian/control)
DEB_PACKAGE := draw-your-guns

# Integración con el escritorio (.desktop, metainfo e icono)
APPSDIR := $(PREFIX)/share/applications
METAINFODIR := $(PREFIX)/share/metainfo
ICONDIR := $(PREFIX)/share/icons/hicolor/256x256/apps

# Usa ccache solo si está instalado (en el SDK de Flatpak no lo está).
CCACHE := $(shell command -v ccache 2>/dev/null)
CXX := $(CCACHE) g++
# CXXFLAGS, CPPFLAGS y LDFLAGS se pueden pasar desde fuera: al construir el .deb,
# debhelper exporta los de dpkg-buildflags (optimización y hardening).
CXXFLAGS ?= -O2
# Flags que el proyecto necesita siempre (avisos y dependencias automáticas):
# van aparte para que no se pierdan si se sobrescribe CXXFLAGS.
PROJECT_CXXFLAGS := -Wall -Wextra -MMD -MP
# Ruta de los assets una vez instalado (la usa ResourceManager).
DEFINES := -DDATA_DIR=\"$(DATADIR)/\"

SRCS := $(shell find $(SRC_DIR) -type f -name '*.cpp')
I18N_SRCS := $(shell find $(SRC_DIR) -type f \( -name '*.cpp' -o -name '*.hpp' \))
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)
INC_DIRS := $(shell find $(SRC_DIR) -type d)
INC_FLAGS := $(addprefix -I,$(INC_DIRS)) -I vendor/include
LIB_FLAGS := -L vendor/lib
LDLIBS := -lraylib -lGL -lm -lpthread -lrt -lX11

.PHONY: all build install uninstall dist deb clean FORCE translations update-pot update-po

all: build

build: translations $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LIB_FLAGS) $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(PROJECT_CXXFLAGS) $(DEFINES) $(INC_FLAGS) -c -o $@ $<

# Si cambia PREFIX hay que recompilar ResourceManager (lleva DATA_DIR dentro).
PREFIX_STAMP := $(BUILD)/prefix.stamp
$(PREFIX_STAMP): FORCE
	@mkdir -p $(BUILD)
	@echo '$(DATADIR)' | cmp -s - $@ || echo '$(DATADIR)' > $@
$(BUILD)/resources/ResourceManager.o: $(PREFIX_STAMP)

-include $(DEPS)

# Los assets se copian con install en vez de cp: así quedan con permisos 0644
# aunque en el origen no los tengan (p. ej. en /mnt/c desde WSL salen con 0777).
# Las rutas de destino van entre comillas: DESTDIR puede tener espacios (al
# construir el .deb es la ruta absoluta del proyecto, p. ej. ".../1er Cuatri/...").
install: build
	install -Dm755 $(TARGET) '$(DESTDIR)$(BINDIR)/$(APP_NAME)'
	cd assets && find . -type f -exec install -Dm644 {} '$(DESTDIR)$(DATADIR)/assets/{}' \;
	install -Dm644 $(FLATPAK_DIR)/$(APP_ID).desktop '$(DESTDIR)$(APPSDIR)/$(APP_ID).desktop'
	install -Dm644 $(FLATPAK_DIR)/$(APP_ID).metainfo.xml '$(DESTDIR)$(METAINFODIR)/$(APP_ID).metainfo.xml'
	install -Dm644 $(FLATPAK_DIR)/$(APP_ID).png '$(DESTDIR)$(ICONDIR)/$(APP_ID).png'
	install -d '$(DESTDIR)$(DATADIR)/assets/locales/es_ES/LC_MESSAGES'
	install -m644 locale/es_ES/LC_MESSAGES/draw_your_guns.mo \
		'$(DESTDIR)$(DATADIR)/assets/locales/es_ES/LC_MESSAGES/draw_your_guns.mo'
	install -d '$(DESTDIR)$(DATADIR)/assets/locales/en_US/LC_MESSAGES'
	install -m644 locale/en_US/LC_MESSAGES/draw_your_guns.mo \
		'$(DESTDIR)$(DATADIR)/assets/locales/en_US/LC_MESSAGES/draw_your_guns.mo'

uninstall:
	$(RM) '$(DESTDIR)$(BINDIR)/$(APP_NAME)'
	$(RM) -r '$(DESTDIR)$(DATADIR)'
	$(RM) '$(DESTDIR)$(APPSDIR)/$(APP_ID).desktop'
	$(RM) '$(DESTDIR)$(METAINFODIR)/$(APP_ID).metainfo.xml'
	$(RM) '$(DESTDIR)$(ICONDIR)/$(APP_ID).png'

# Construye el Flatpak con flatpak-builder y lo exporta a un único fichero instalable.
# --disable-rofiles-fuse: rofiles-fuse no puede montarse sobre algunos sistemas de
# ficheros (p. ej. /mnt/c en WSL); sin él la build funciona igual, solo sin esa protección.
dist:
	flatpak-builder --force-clean --disable-rofiles-fuse --repo=$(FLATPAK_REPO) $(FLATPAK_BUILD) $(MANIFEST)
	flatpak build-bundle $(FLATPAK_REPO) $(BUNDLE) $(APP_ID)

# Construye el .deb con debhelper (debian/rules llama a las reglas clean, build e
# install de este Makefile). Antes: sudo apt build-dep .  (instala Build-Depends)
#   -us -uc: no firmar   -b: solo el paquete binario
# dpkg-buildpackage deja el .deb en el directorio padre: se trae a la raíz del
# proyecto y se borran los demás ficheros que genera allí (.changes, .buildinfo
# y el paquete de símbolos de depuración).
deb:
	dpkg-buildpackage -us -uc -b
	mv ../$(DEB_PACKAGE)_*.deb .
	$(RM) ../$(DEB_PACKAGE)_*.changes ../$(DEB_PACKAGE)_*.buildinfo ../$(DEB_PACKAGE)-dbgsym_*

clean:
	$(RM) $(TARGET)
	$(RM) -r $(BUILD)
	$(RM) -r $(FLATPAK_BUILD) $(FLATPAK_REPO) .flatpak-builder
	$(RM) $(BUNDLE)
	$(RM) $(DEB_PACKAGE)_*.deb
	$(RM) -r locale

# Traducciones: compila cada .po a su .mo
translations: locale/es_ES/LC_MESSAGES/draw_your_guns.mo \
              locale/en_US/LC_MESSAGES/draw_your_guns.mo

locale/es_ES/LC_MESSAGES/draw_your_guns.mo: po/es_ES.po
	@mkdir -p locale/es_ES/LC_MESSAGES
	msgfmt --check -o locale/es_ES/LC_MESSAGES/draw_your_guns.mo po/es_ES.po

locale/en_US/LC_MESSAGES/draw_your_guns.mo: po/en_US.po
	@mkdir -p locale/en_US/LC_MESSAGES
	msgfmt --check -o locale/en_US/LC_MESSAGES/draw_your_guns.mo po/en_US.po

update-pot:
	xgettext --from-code=UTF-8 --keyword=_ \
	  --output=po/draw_your_guns.pot $(I18N_SRCS)

update-po: update-pot
	msgmerge --update --backup=none po/es_ES.po po/draw_your_guns.pot
	msgmerge --update --backup=none po/en_US.po po/draw_your_guns.pot