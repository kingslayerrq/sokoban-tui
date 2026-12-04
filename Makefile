# Sokoban TUI
#
#   make             build bin/sokoban (bin\sokoban.exe on Windows)
#   make run         build, then start the game from the project root
#   make clean       remove obj/ and bin/
#   make SANITIZE=1  macOS/Linux: build with AddressSanitizer and UBSan
#   make STATIC=1    Windows: link statically so the .exe runs without MSYS2
#
# The game logic in src/core is compiled into a static library (libcore.a),
# which is then linked into the executable with the ncurses UI in src/ui and
# the operating-system path lookups in src/platform.

CXX      ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g -Isrc -MMD -MP
LDFLAGS  :=

OBJ_DIR  := obj
BIN_DIR  := bin

# ---------------------------------------------------------------- platform --

EXE         :=
QUIET       := 2>/dev/null
POSIX_SHELL := 1
PKG_STATIC  :=
CURSES_DEFS :=

# Windows sets OS=Windows_NT, but an MSYS2 shell does not always pass it on,
# so also recognise uname values such as MINGW64_NT-10.0 or MSYS_NT-10.0.
WINDOWS :=
ifeq ($(OS),Windows_NT)
  WINDOWS := 1
else
  ifneq ($(findstring _NT,$(shell uname -s)),)
    WINDOWS := 1
  endif
endif

ifdef WINDOWS
  EXE := .exe
  # No redirection on Windows: a plain command is started by make itself,
  # which works whichever shell (cmd.exe, Git sh, MSYS2 sh) make would use.
  QUIET :=
  # With no POSIX sh on PATH, GNU make runs recipes through cmd.exe and
  # leaves SHELL at its built-in default of "sh.exe".
  ifeq ($(SHELL),sh.exe)
    POSIX_SHELL :=
  endif
  ifeq ($(STATIC),1)
    PKG_STATIC  := --static
    CURSES_DEFS := -DNCURSES_STATIC
    LDFLAGS     += -static
  endif
else
  # MinGW has no sanitizer runtime, so this is macOS/Linux only.
  ifeq ($(SANITIZE),1)
    CXXFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
    LDFLAGS  += -fsanitize=address,undefined
  endif
endif

TARGET   := $(BIN_DIR)/sokoban$(EXE)
CORE_LIB := $(OBJ_DIR)/libcore.a

# Shell commands that differ between a POSIX sh and cmd.exe.
ifdef POSIX_SHELL
  mkdir_p = mkdir -p $(1)
  rm_rf   = rm -rf $(1)
  RUN     = ./$(TARGET)
else
  winpath = $(subst /,\,$(1))
  mkdir_p = if not exist "$(call winpath,$(1))" mkdir "$(call winpath,$(1))"
  rm_rf   = if exist "$(call winpath,$(1))" rmdir /s /q "$(call winpath,$(1))"
  RUN     = $(call winpath,$(TARGET))
endif

# ------------------------------------------------------------------ ncurses --

# Ask pkg-config for the wide-character build first, then the plain one.
# If pkg-config is missing (stock macOS), fall back to the system library.
CURSES_CFLAGS := $(shell pkg-config --cflags ncursesw $(QUIET))
CURSES_LIBS   := $(shell pkg-config --libs $(PKG_STATIC) ncursesw $(QUIET))
ifeq ($(strip $(CURSES_LIBS)),)
  CURSES_CFLAGS := $(shell pkg-config --cflags ncurses $(QUIET))
  CURSES_LIBS   := $(shell pkg-config --libs $(PKG_STATIC) ncurses $(QUIET))
endif
ifeq ($(strip $(CURSES_LIBS)),)
  CURSES_LIBS := -lncurses
endif
# Treat the ncurses headers as system headers: no warnings from them, and
# they stay out of the generated .d dependency files. The space after
# -isystem matters: MSYS2 shells mangle the joined form "-isystemC:/...".
CURSES_CFLAGS := $(patsubst -I%,-isystem %,$(CURSES_CFLAGS))

# -------------------------------------------------------------------- files --

CORE_SRCS := $(wildcard src/core/*.cpp)
APP_SRCS  := src/main.cpp $(wildcard src/ui/*.cpp) $(wildcard src/platform/*.cpp)
CORE_OBJS := $(CORE_SRCS:src/%.cpp=$(OBJ_DIR)/%.o)
APP_OBJS  := $(APP_SRCS:src/%.cpp=$(OBJ_DIR)/%.o)
DEPS      := $(CORE_OBJS:.o=.d) $(APP_OBJS:.o=.d)

# -------------------------------------------------------------------- rules --

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(APP_OBJS) $(CORE_LIB)
	@$(call mkdir_p,$(BIN_DIR))
	$(CXX) $(LDFLAGS) -o $@ $(APP_OBJS) $(CORE_LIB) $(CURSES_LIBS)

$(CORE_LIB): $(CORE_OBJS)
	$(AR) rcs $@ $(CORE_OBJS)

# Only the UI gets the ncurses flags, so src/core cannot depend on ncurses.
$(APP_OBJS): CXXFLAGS += $(CURSES_DEFS) $(CURSES_CFLAGS)

$(OBJ_DIR)/%.o: src/%.cpp
	@$(call mkdir_p,$(patsubst %/,%,$(dir $@)))
	$(CXX) $(CXXFLAGS) -c $< -o $@

# The game finds levels/ from its own location (bin/ is one folder below it),
# so it also starts correctly from any other directory.
run: $(TARGET)
	$(RUN)

clean:
	$(call rm_rf,$(OBJ_DIR))
	$(call rm_rf,$(BIN_DIR))

-include $(DEPS)
