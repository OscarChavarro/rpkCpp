SHELL := /bin/sh

# Toolchain (override from environment if needed)
CXX ?= g++
AR ?= ar
RM ?= rm -f
MKDIR_P ?= mkdir -p

# Build options for old gmake/gcc environments
CPPFLAGS := -DRAYTRACING_ENABLED
# This port is serial: VITRAL is built with its single threaded replacement of
# pthreads, as VITRAL's own legacy Makefiles do by default
CPPFLAGS += -DVITRAL_WITHOUT_PTHREADS
# VITRAL's java layer throws exceptions, as in VITRAL's own legacy Makefiles
# (gcc 2.7.2 needs -fhandle-exceptions -frtti here, see turboc/legacy.mk there)
CXXFLAGS ?= -O0 -g -Wall
LDFLAGS ?=
LDLIBS ?= -lm

# PNG output of VITRAL's ImagePersistence (the golden images are PNG files):
# build with WITH_PNG= on a system without libpng (PPM and PIC output only)
WITH_PNG ?= 1
ifneq ($(WITH_PNG),)
CPPFLAGS += -DVITRAL_WITH_PNG
LDLIBS += -lpng -lz
endif

# Gzip-compressed scenes, read by the MGF reader through VITRAL's
# GzipPersistenceElement: build with WITH_ZLIB= on a system without zlib
WITH_ZLIB ?= 1
ifneq ($(WITH_ZLIB),)
CPPFLAGS += -DVITRAL_WITH_ZLIB
LDLIBS += -lz
endif

ROOT_DIR := .
# VITRAL is not copied into this repository: its sources are the ones of the
# Turbo C++ port of a checkout of https://github.com/OscarChavarro/vitral
# (the CMake build clones it when it is missing; here it is cloned by hand)
ifeq ($(VITRAL_HOME),)
VITRAL_HOME := $(HOME)/VITRAL/vitral
endif
VITRAL_DIR := $(VITRAL_HOME)/turboc/base/src/main
ifeq ($(wildcard $(VITRAL_DIR)/vsdk),)
$(error VITRAL not found in $(VITRAL_HOME): clone https://github.com/OscarChavarro/vitral.git there, or give its folder with VITRAL_HOME=<folder>)
endif
BASE_DIR := $(ROOT_DIR)/rpkBase/src/main
APP_DIR := $(ROOT_DIR)/testsuite/ApplicationCases/RenderparkApplication/src

OBJ_DIR := $(ROOT_DIR)/build
BIN_DIR := $(ROOT_DIR)/testsuite/ApplicationCases/RenderparkApplication/build
BIN := $(BIN_DIR)/rpk
BIN_ALIAS := $(BIN_DIR)/rpm

# Without its TrueType reader, which needs FreeType
VITRAL_SRCS := $(filter-out %/Freetype2FontReader.cpp,$(shell find $(VITRAL_DIR) -type f -name '*.cpp'))
BASE_SRCS := $(shell find $(BASE_DIR) -type f -name '*.cpp')
APP_SRCS := $(shell find $(APP_DIR) -type f -name '*.cpp')
SRCS := $(BASE_SRCS) $(APP_SRCS)

OBJS := $(patsubst $(VITRAL_DIR)/%.cpp,$(OBJ_DIR)/vitral/%.o,$(VITRAL_SRCS)) \
    $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(SRCS))

INCLUDES := -I$(VITRAL_DIR) -I$(BASE_DIR) -I$(APP_DIR)

.PHONY: all clean dirs

all: $(BIN) $(BIN_ALIAS)

dirs:
	@$(MKDIR_P) $(OBJ_DIR)
	@$(MKDIR_P) $(BIN_DIR)

$(BIN): dirs $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)

$(BIN_ALIAS): $(BIN)
	@cp $(BIN) $(BIN_ALIAS)

$(OBJ_DIR)/vitral/%.o: $(VITRAL_DIR)/%.cpp
	@$(MKDIR_P) $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(OBJ_DIR)/%.o: %.cpp
	@$(MKDIR_P) $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	$(RM) -r $(OBJ_DIR)
	$(RM) $(BIN) $(BIN_ALIAS)
