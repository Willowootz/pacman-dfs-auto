# Pac-Man with DFS Autopilot - cross-platform build
#
# Detects Windows vs *nix at make time.  On Windows we expect raylib to
# live under tools/raylib/ (extracted from the official MinGW release zip)
# and we link against the Win32 libs raylib needs.  On Linux/macOS we
# assume raylib is already installed system-wide (apt / brew).

ifeq ($(OS),Windows_NT)
    EXE_EXT     := .exe
    RAYLIB_DIR  := tools/raylib
    EXTRA_INC   := -I$(RAYLIB_DIR)/include
    EXTRA_LIB   := -L$(RAYLIB_DIR)/lib
    LDLIBS      := -lraylib -lopengl32 -lgdi32 -lwinmm
    RM          := rm -f
else
    EXE_EXT     :=
    EXTRA_INC   :=
    EXTRA_LIB   :=
    LDLIBS      := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    RM          := rm -f
endif

CXX        ?= g++
CXXFLAGS   := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc $(EXTRA_INC)
LDFLAGS    := $(EXTRA_LIB)

SRC_DIR    := src
SRCS       := $(wildcard $(SRC_DIR)/*.cpp)
OBJS       := $(SRCS:.cpp=.o)
DEPS       := $(OBJS:.o=.d)
TARGET     := pacman$(EXE_EXT)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS) $(LDLIBS)

$(SRC_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

run: $(TARGET)
	./$(TARGET)

clean:
	$(RM) $(OBJS) $(DEPS) $(TARGET)
