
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

# Both theme variants are required for a complete release.
WELCOME_IMAGES := bienvenida bienvenida_oscura
WELCOME_RESOURCES := $(addprefix $(ROMFS)/,$(addsuffix .t3x,$(WELCOME_IMAGES)))
MANUAL_DIAGRAMS := diagrama_es diagrama_en diagrama_es_dark diagrama_en_dark
MANUAL_CONTROLS_LIGHT := manual_controls_es manual_controls_en
MANUAL_CONTROLS_DARK := $(addsuffix _dark,$(MANUAL_CONTROLS_LIGHT))
MANUAL_CONTROLS := $(MANUAL_CONTROLS_LIGHT) $(MANUAL_CONTROLS_DARK)
HANDEDNESS_LIGHT := zurdo_es zurdo_en diestro_es diestro_en
HANDEDNESS_DARK := $(addsuffix _dark,$(HANDEDNESS_LIGHT))
HANDEDNESS_IMAGES := $(HANDEDNESS_LIGHT) $(HANDEDNESS_DARK)
MANUAL_RESOURCES := $(addprefix $(ROMFS)/,$(addsuffix .t3x,$(MANUAL_DIAGRAMS) $(MANUAL_CONTROLS)))
HANDEDNESS_RESOURCES := $(addprefix $(ROMFS)/,$(addsuffix .t3x,$(HANDEDNESS_IMAGES)))
export LAURA_VISUAL_RESOURCES := $(addprefix $(CURDIR)/,$(WELCOME_RESOURCES) $(MANUAL_RESOURCES) $(HANDEDNESS_RESOURCES))

.PHONY: all clean purge-obsolete-resources

all: purge-obsolete-resources $(BUILD) $(GFXBUILD) $(DEPSDIR) \
     $(WELCOME_RESOURCES) $(ROMFS)/about_audio.pcm \
     $(MANUAL_RESOURCES) $(HANDEDNESS_RESOURCES) \
     $(ROMFS)/flag_es.t3x $(ROMFS)/flag_en.t3x \
     $(ROMFS_T3XFILES) $(T3XHFILES)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile APP_TITLE="$(APP_TITLE)" APP_DESCRIPTION="$(APP_DESCRIPTION)" APP_AUTHOR="$(APP_AUTHOR)"

purge-obsolete-resources:
	@rm -f $(ROMFS)/diagram_es.t3x $(ROMFS)/diagram_en.t3x \
	       $(ROMFS)/diagram_es_resized.png $(ROMFS)/diagram_en_resized.png \
	       $(ROMFS)/manual_controls_es_resized.png $(ROMFS)/manual_controls_en_resized.png \
	       $(ROMFS)/splash.t3x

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
# Audio original del banner e imágenes de bienvenida
# --------------------------------------------------

$(ROMFS)/about_audio.pcm: assets/banner.bin tools/extract_about_audio.py
	@echo "Extrayendo sonido original del banner..."
	@python3 tools/extract_about_audio.py $< $@

# 800x480 artwork is downsampled to the top screen's 400x240 pixels.
# Centered crop handles small aspect-ratio differences without stretching.
$(addprefix $(BUILD)/,$(addsuffix _resized.png,$(WELCOME_IMAGES))): $(BUILD)/%_resized.png: assets/%.png Makefile | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -filter Lanczos -resize '400x240^' -gravity center -extent 400x240 -alpha off -strip $@; \
	else \
		convert $< -filter Lanczos -resize '400x240^' -gravity center -extent 400x240 -alpha off -strip $@; \
	fi

$(WELCOME_RESOURCES): $(ROMFS)/%.t3x: $(BUILD)/%_resized.png
	@mkdir -p $(ROMFS)
	@echo "Convirtiendo bienvenida a pantalla completa (400x240)..."
	@tex3ds -o $@ $<

# Preserve the original diagram geometry in both themes for interactive
# panning and normalized highlight coordinates. Do not pad or crop.
$(addprefix $(BUILD)/,$(addsuffix _resized.png,$(MANUAL_DIAGRAMS))): $(BUILD)/%_resized.png: assets/manual/%.png Makefile | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -filter Lanczos -resize '768x>' $@; \
	else \
		convert $< -filter Lanczos -resize '768x>' $@; \
	fi

$(addprefix $(BUILD)/,$(addsuffix _resized.png,$(MANUAL_CONTROLS_LIGHT))): $(BUILD)/%_resized.png: assets/manual/%.png Makefile | $(BUILD)
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -filter Lanczos -resize '352x>' $@; \
	else \
		convert $< -filter Lanczos -resize '352x>' $@; \
	fi

# The Circle Pad instruction card is monochrome. Derive the dark variant
# from its original artwork rather than duplicating the source PNG.
$(addprefix $(BUILD)/,$(addsuffix _resized.png,$(MANUAL_CONTROLS_DARK))): $(BUILD)/%_dark_resized.png: $(BUILD)/%_resized.png Makefile
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -background white -alpha remove -alpha off -colorspace gray -negate +level 7%,96% $@; \
	else \
		convert $< -background white -alpha remove -alpha off -colorspace gray -negate +level 7%,96% $@; \
	fi

$(MANUAL_RESOURCES): $(ROMFS)/%.t3x: $(BUILD)/%_resized.png
	@mkdir -p $(ROMFS)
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
# Gráficas de lateralidad: originales de proporción 5:3, textura 400x240.
# El PNG intermedio permanece en build, no aumenta el ROMFS.
# --------------------------------------------------

# The eight source images are 800x480. Downsample once to native LCD size.
# Select ImageMagick once; both source formats share the same conversion.
IMAGEMAGICK := $(shell if command -v magick >/dev/null 2>&1; then echo magick; else echo convert; fi)

$(addprefix $(BUILD)/,$(addsuffix .png,$(HANDEDNESS_LIGHT))): $(BUILD)/%.png: assets/handedness/%.jpg Makefile | $(BUILD)
$(addprefix $(BUILD)/,$(addsuffix .png,$(HANDEDNESS_DARK))): $(BUILD)/%.png: assets/handedness/%.png Makefile | $(BUILD)
$(addprefix $(BUILD)/,$(addsuffix .png,$(HANDEDNESS_IMAGES))):
	@$(IMAGEMAGICK) $< -filter Lanczos -resize 400x240 -alpha off -strip $@

$(HANDEDNESS_RESOURCES): $(ROMFS)/%.t3x: $(BUILD)/%.png
	@mkdir -p $(ROMFS)
	@tex3ds -o $@ $<

# --------------------------------------------------
# Limpiar
# --------------------------------------------------

clean:
	@echo "Limpiando compilacion..."
	@rm -fr $(BUILD) $(TARGET).3dsx \
	        $(TARGET).smdh $(TARGET).elf \
	        $(ROMFS)/splash.t3x $(WELCOME_RESOURCES) $(ROMFS)/about_audio.pcm \
	        $(ROMFS)/diagram_es.t3x $(ROMFS)/diagram_en.t3x \
	        $(ROMFS)/diagram_es_resized.png $(ROMFS)/diagram_en_resized.png \
	        $(ROMFS)/manual_controls_es_resized.png $(ROMFS)/manual_controls_en_resized.png \
	        $(ROMFS)/flag_es.t3x $(ROMFS)/flag_en.t3x \
	        $(MANUAL_RESOURCES) $(HANDEDNESS_RESOURCES)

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

$(OUTPUT).3dsx: $(OUTPUT).elf $(_3DSXDEPS) $(LAURA_VISUAL_RESOURCES)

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
