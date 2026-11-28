# Makefile con regla build y dependencias automáticas (-MMD -MP)
# Compila por ficheros: cada .cpp genera su .o y su .d en build/
#
# Reglas:
#   make / make build        Compila el juego.
#   make install             Instala en $(DESTDIR)$(PREFIX) (por defecto /usr/local).
#   make uninstall           Elimina lo instalado por 'make install'.
#   make dist                Genera el paquete Flatpak ($(BUNDLE)).
#   make clean               Borra binario, objetos y restos del empaquetado.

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

# Usa ccache solo si está instalado (en el SDK de Flatpak no lo está).
CCACHE := $(shell command -v ccache 2>/dev/null)
CXX := $(CCACHE) g++
CXXFLAGS := -Wall -Wextra -MMD -MP
# Ruta de los assets una vez instalado (la usa ResourceManager).
DEFINES := -DDATA_DIR=\"$(DATADIR)/\"

SRCS := $(shell find $(SRC_DIR) -type f -name '*.cpp')
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)
INC_DIRS := $(shell find $(SRC_DIR) -type d)
INC_FLAGS := $(addprefix -I,$(INC_DIRS)) -I vendor/include
LIB_FLAGS := -L vendor/lib
LDLIBS := -lraylib -lGL -lm -lpthread -lrt -lX11

.PHONY: all build install uninstall dist clean FORCE

all: build

build: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) -o $@ $^ $(LIB_FLAGS) $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEFINES) $(INC_FLAGS) -c -o $@ $<

# Si cambia PREFIX hay que recompilar ResourceManager (lleva DATA_DIR dentro).
PREFIX_STAMP := $(BUILD)/prefix.stamp
$(PREFIX_STAMP): FORCE
	@mkdir -p $(BUILD)
	@echo '$(DATADIR)' | cmp -s - $@ || echo '$(DATADIR)' > $@
$(BUILD)/resources/ResourceManager.o: $(PREFIX_STAMP)

-include $(DEPS)

install: build
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/$(APP_NAME)
	install -d $(DESTDIR)$(DATADIR)
	cp -r assets $(DESTDIR)$(DATADIR)/

uninstall:
	$(RM) $(DESTDIR)$(BINDIR)/$(APP_NAME)
	$(RM) -r $(DESTDIR)$(DATADIR)

# Construye el Flatpak con flatpak-builder y lo exporta a un único fichero instalable.
dist:
	flatpak-builder --force-clean --repo=$(FLATPAK_REPO) $(FLATPAK_BUILD) $(MANIFEST)
	flatpak build-bundle $(FLATPAK_REPO) $(BUNDLE) $(APP_ID)

clean:
	$(RM) $(TARGET)
	$(RM) -r $(BUILD)
	$(RM) -r $(FLATPAK_BUILD) $(FLATPAK_REPO) .flatpak-builder
	$(RM) $(BUNDLE)
