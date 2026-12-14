
.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error "No se encuentra DEVKITARM. Comprueba la instalacion de devkitPro.")
endif

TOPDIR ?= $(CURDIR)

include $(DEVKITARM)/3ds_rules

# --------------------------------------------------
# Configuracion general
# --------------------------------------------------

TARGET := Laura

BUILD := build
SOURCES := source
DATA :=
INCLUDES := include
GRAPHICS := gfx
GFXBUILD := $(BUILD)
ROMFS := romfs

# --------------------------------------------------
# Metadatos
# --------------------------------------------------

APP_TITLE := Laura
APP_DESCRIPTION := Procesador de textos para Nintendo 3DS
APP_AUTHOR := Fabian Contreras

# Exportar los metadatos al sub-make que genera el SMDH de Homebrew Launcher.
export APP_TITLE APP_DESCRIPTION APP_AUTHOR

ICON := assets/icon.png

# --------------------------------------------------
# Rutas de libctru
# --------------------------------------------------

CTRULIB ?= $(DEVKITPRO)/libctru

LIBDIRS := $(CTRULIB)

export INCLUDE := -I$(TOPDIR)/include \
                  -I$(CTRULIB)/include \
                  -I$(TOPDIR)/$(BUILD)

# --------------------------------------------------
# Arquitectura Nintendo 3DS
# --------------------------------------------------

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS := -g -Wall -Wextra -O2 -mword-relocations \
          -ffunction-sections -fdata-sections \
          $(ARCH) \
          $(INCLUDE) \
          -D__3DS__

CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17

ASFLAGS := -g $(ARCH) $(INCLUDE)

LDFLAGS = -specs=3dsx.specs -g $(ARCH) \
          -Wl,-Map,$(notdir $*.map)

LIBS := -lcitro2d -lcitro3d -lctru -lm

# --------------------------------------------------
# Primera fase: preparacion
# --------------------------------------------------

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)
export TOPDIR := $(CURDIR)

export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
                $(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir)) \
                $(foreach dir,$(DATA),$(CURDIR)/$(dir))

export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))

PICAFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.v.pica)))
SHLISTFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.shlist)))

GFXFILES := $(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.t3s)))
BINFILES := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

# --------------------------------------------------
# Seleccion del enlazador
# --------------------------------------------------

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

# --------------------------------------------------
# Recursos graficos
# --------------------------------------------------

ifeq ($(GFXBUILD),$(BUILD))
export T3XFILES := $(GFXFILES:.t3s=.t3x)
else
export ROMFS_T3XFILES := $(patsubst %.t3s,$(GFXBUILD)/%.t3x,$(GFXFILES))
export T3XHFILES := $(patsubst %.t3s,$(BUILD)/%.h,$(GFXFILES))
endif

# --------------------------------------------------
# Archivos objeto
# --------------------------------------------------

export OFILES_SOURCES := $(CPPFILES:.cpp=.o) \
                         $(CFILES:.c=.o) \
                         $(SFILES:.s=.o)

export OFILES_BIN := $(addsuffix .o,$(BINFILES)) \
                     $(PICAFILES:.v.pica=.shbin.o) \
                     $(SHLISTFILES:.shlist=.shbin.o) \
                     $(addsuffix .o,$(T3XFILES))

export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)

export HFILES := $(PICAFILES:.v.pica=_shbin.h) \
                 $(SHLISTFILES:.shlist=_shbin.h) \
                 $(addsuffix .h,$(subst .,_,$(BINFILES))) \
                 $(GFXFILES:.t3s=.h)

# --------------------------------------------------
# Bibliotecas
# --------------------------------------------------

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

# --------------------------------------------------
# Configuracion SMDH
# --------------------------------------------------

export _3DSXDEPS := $(if $(NO_SMDH),,$(OUTPUT).smdh)

export APP_ICON := $(TOPDIR)/$(ICON)

ifeq ($(strip $(NO_SMDH)),)
export _3DSXFLAGS += --smdh=$(CURDIR)/$(TARGET).smdh
endif

ifneq ($(ROMFS),)
export _3DSXFLAGS += --romfs=$(CURDIR)/$(ROMFS)
endif

# --------------------------------------------------
# Objetivos principales
# --------------------------------------------------

# The full-screen welcome artwork is optional until its source is uploaded.
WELCOME_ART := $(wildcard assets/bienvenida.png)
WELCOME_RESOURCE := $(if $(WELCOME_ART),$(ROMFS)/bienvenida.t3x)

.PHONY: all clean purge-legacy-manual-png purge-unused-welcome

all: purge-legacy-manual-png purge-unused-welcome $(BUILD) $(GFXBUILD) $(DEPSDIR) \
     $(ROMFS)/splash.t3x $(WELCOME_RESOURCE) $(ROMFS)/about_audio.pcm \
     $(ROMFS)/diagram_es.t3x \
     $(ROMFS)/diagram_en.t3x \
     $(ROMFS)/manual_controls_es.t3x \
     $(ROMFS)/manual_controls_en.t3x \
     $(ROMFS)/flag_es.t3x \
     $(ROMFS)/flag_en.t3x \
     $(ROMFS)/zurdo_es.t3x $(ROMFS)/zurdo_en.t3x \
     $(ROMFS)/diestro_es.t3x $(ROMFS)/diestro_en.t3x \
     $(ROMFS_T3XFILES) $(T3XHFILES)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile APP_TITLE="$(APP_TITLE)" APP_DESCRIPTION="$(APP_DESCRIPTION)" APP_AUTHOR="$(APP_AUTHOR)"

purge-legacy-manual-png:
	@rm -f $(ROMFS)/diagram_es_resized.png $(ROMFS)/diagram_en_resized.png \
	       $(ROMFS)/manual_controls_es_resized.png $(ROMFS)/manual_controls_en_resized.png

purge-unused-welcome:
	@if [ ! -f assets/bienvenida.png ]; then rm -f $(ROMFS)/bienvenida.t3x; fi

$(BUILD):
	@mkdir -p $@

ifneq ($(GFXBUILD),$(BUILD))
$(GFXBUILD):
	@mkdir -p $@
endif

ifneq ($(DEPSDIR),$(BUILD))
$(DEPSDIR):
	@mkdir -p $@
endif

# --------------------------------------------------
# Conversion del splash original
# --------------------------------------------------

$(ROMFS)/about_audio.pcm: assets/banner.bin tools/extract_about_audio.py
	@echo "Extrayendo sonido original del banner..."
	@python3 tools/extract_about_audio.py $< $@

$(ROMFS)/splash.t3x: assets/splash.png
	@echo "Convirtiendo splash original a formato T3X..."
	@mkdir -p $(ROMFS)
	@tex3ds -o $@ $<

# 800x480 artwork is downsampled to the top screen's 400x240 pixels.
# Centered crop handles small aspect-ratio differences without stretching.
$(BUILD)/bienvenida_resized.png: assets/bienvenida.png | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -filter Lanczos -resize '400x240^' -gravity center -extent 400x240 -alpha off -strip $@; \
	else \
		convert $< -filter Lanczos -resize '400x240^' -gravity center -extent 400x240 -alpha off -strip $@; \
	fi

$(ROMFS)/bienvenida.t3x: $(BUILD)/bienvenida_resized.png
	@mkdir -p $(ROMFS)
	@echo "Convirtiendo bienvenida a pantalla completa (400x240)..."
	@tex3ds -o $@ $<

$(BUILD)/diagram_es_resized.png: assets/manual/diagram_es.png | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -filter Lanczos -resize '768x>' $@; \
	else \
		convert $< -filter Lanczos -resize '768x>' $@; \
	fi

$(ROMFS)/diagram_es.t3x: $(BUILD)/diagram_es_resized.png
	@mkdir -p $(ROMFS)
	@echo "Convirtiendo diagrama del manual en español (Lanczos, tamaño de visualización)..."
	@tex3ds -o $@ $<

$(BUILD)/diagram_en_resized.png: assets/manual/diagram_en.png | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -filter Lanczos -resize '768x>' $@; \
	else \
		convert $< -filter Lanczos -resize '768x>' $@; \
	fi

$(ROMFS)/diagram_en.t3x: $(BUILD)/diagram_en_resized.png
	@mkdir -p $(ROMFS)
	@echo "Convirtiendo diagrama del manual en inglés (Lanczos, tamaño de visualización)..."
	@tex3ds -o $@ $<


$(BUILD)/manual_controls_es_resized.png: assets/manual/manual_controls_es.png | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -filter Lanczos -resize '352x>' $@; \
	else \
		convert $< -filter Lanczos -resize '352x>' $@; \
	fi

$(ROMFS)/manual_controls_es.t3x: $(BUILD)/manual_controls_es_resized.png
	@mkdir -p $(ROMFS)
	@echo "Convirtiendo indicación de controles del manual en español (Lanczos, tamaño de visualización)..."
	@tex3ds -o $@ $<

$(BUILD)/manual_controls_en_resized.png: assets/manual/manual_controls_en.png | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -filter Lanczos -resize '352x>' $@; \
	else \
		convert $< -filter Lanczos -resize '352x>' $@; \
	fi

$(ROMFS)/manual_controls_en.t3x: $(BUILD)/manual_controls_en_resized.png
	@mkdir -p $(ROMFS)
	@echo "Convirtiendo indicación de controles del manual en inglés (Lanczos, tamaño de visualización)..."
	@tex3ds -o $@ $<

$(ROMFS)/flag_es.t3x: assets/flags/flag_es.png
	@echo "Convirtiendo bandera española..."
	@mkdir -p $(ROMFS)
	@tex3ds -o $@ $<

$(ROMFS)/flag_en.t3x: assets/flags/flag_en.png
	@echo "Convirtiendo bandera inglesa..."
	@mkdir -p $(ROMFS)
	@tex3ds -o $@ $<


# --------------------------------------------------
# Gráficas de lateralidad: JPG original 800x480, textura 400x240.
# El PNG intermedio permanece en build, no aumenta el ROMFS.
# --------------------------------------------------

HANDEDNESS_IMAGES := zurdo_es zurdo_en diestro_es diestro_en
$(addprefix $(BUILD)/,$(addsuffix .png,$(HANDEDNESS_IMAGES))): $(BUILD)/%.png: assets/handedness/%.jpg | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -resize 400x240 -strip $@; \
	else \
		convert $< -resize 400x240 -strip $@; \
	fi

$(addprefix $(ROMFS)/,$(addsuffix .t3x,$(HANDEDNESS_IMAGES))): $(ROMFS)/%.t3x: $(BUILD)/%.png
	@mkdir -p $(ROMFS)
	@tex3ds -o $@ $<

# --------------------------------------------------
# Limpiar
# --------------------------------------------------

clean:
	@echo "Limpiando compilacion..."
	@rm -fr $(BUILD) $(TARGET).3dsx \
	        $(TARGET).smdh $(TARGET).elf \
	        $(ROMFS)/splash.t3x $(ROMFS)/bienvenida.t3x $(ROMFS)/about_audio.pcm \
	        $(ROMFS)/diagram_es.t3x $(ROMFS)/diagram_es_resized.png \
	        $(ROMFS)/diagram_en.t3x $(ROMFS)/diagram_en_resized.png \
	        $(ROMFS)/manual_controls_es.t3x $(ROMFS)/manual_controls_en.t3x \
	        $(ROMFS)/manual_controls_es_resized.png $(ROMFS)/manual_controls_en_resized.png \
	        $(ROMFS)/flag_es.t3x $(ROMFS)/flag_en.t3x \
	        $(addprefix $(ROMFS)/,$(addsuffix .t3x,$(HANDEDNESS_IMAGES)))

# --------------------------------------------------
# Conversion de graficos adicionales
# --------------------------------------------------

$(GFXBUILD)/%.t3x $(BUILD)/%.h: %.t3s
	@echo "Convirtiendo recurso grafico: $(notdir $<)"
	@tex3ds -i $< -H $(BUILD)/$*.h \
	        -d $(DEPSDIR)/$*.d \
	        -o $(GFXBUILD)/$*.t3x

# --------------------------------------------------
# Segunda fase: compilacion
# --------------------------------------------------

else

$(OUTPUT).3dsx: $(OUTPUT).elf $(_3DSXDEPS)

$(OFILES_SOURCES): $(HFILES)

$(OUTPUT).elf: $(OFILES)

%.bin.o %_bin.h: %.bin
	@echo "Convirtiendo archivo: $(notdir $<)"
	@$(bin2o)

.PRECIOUS: %.t3x %.shbin

%.t3x.o %_t3x.h: %.t3x
	@$(SILENTMSG) $(notdir $<)
	@$(bin2o)

%.shbin.o %_shbin.h: %.shbin
	@$(SILENTMSG) $(notdir $<)
	@$(bin2o)

-include $(DEPSDIR)/*.d

endif
