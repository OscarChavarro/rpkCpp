SHELL := /bin/sh

# Toolchain (override from environment if needed)
CXX ?= g++
AR ?= ar
RM ?= rm -f
MKDIR_P ?= mkdir -p

# Build options for old gmake/gcc environments
CPPFLAGS := -DRAYTRACING_ENABLED
CXXFLAGS ?= -O0 -g -Wall -fno-exceptions -fno-rtti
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
# base/ holds only the VITRAL subset (scripts/vitralSubset.txt); RenderPark's
# own classes are in rpkBase/
VITRAL_DIR := $(ROOT_DIR)/base/src/main
BASE_DIR := $(ROOT_DIR)/rpkBase/src/main
APP_DIR := $(ROOT_DIR)/testsuite/ApplicationCases/RenderparkApplication/src

OBJ_DIR := $(ROOT_DIR)/build
BIN_DIR := $(ROOT_DIR)/testsuite/ApplicationCases/RenderparkApplication/build
BIN := $(BIN_DIR)/rpk
BIN_ALIAS := $(BIN_DIR)/rpm

VITRAL_SRCS := $(shell find $(VITRAL_DIR) -type f -name '*.cpp')
BASE_SRCS := $(shell find $(BASE_DIR) -type f -name '*.cpp')
APP_SRCS := $(shell find $(APP_DIR) -type f -name '*.cpp')
SRCS := $(VITRAL_SRCS) $(BASE_SRCS) $(APP_SRCS)

OBJS := $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(SRCS))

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

$(OBJ_DIR)/%.o: %.cpp
	@$(MKDIR_P) $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	$(RM) -r $(OBJ_DIR)
	$(RM) $(BIN) $(BIN_ALIAS)
