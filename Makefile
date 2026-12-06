CXX = g++

# Prefer pkg-config (Linux/macOS), fallback ke sdl2-config (MSYS2 Windows).
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null || sdl2-config --cflags 2>/dev/null || echo "-I/usr/include/SDL2")
SDL_LIBS := $(shell pkg-config --libs sdl2 2>/dev/null || sdl2-config --libs 2>/dev/null || echo "-lSDL2")

# libdl hanya ada di Linux; CMake memakai ${CMAKE_DL_LIBS} secara otomatis.
UNAME_S := $(shell uname -s 2>/dev/null)
ifeq ($(UNAME_S),Linux)
DL_LIBS = -ldl
else
DL_LIBS =
endif

CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude -Ilibs -Ilibs/imgui $(SDL_CFLAGS)
LDFLAGS = $(SDL_LIBS) $(DL_LIBS)

TARGET = bin/kamus_app
TEST_TARGET = bin/kamus_tests

CORE_SRCS = src/TextUtil.cpp \
            src/HashDictionary.cpp \
            src/DictionaryData.cpp \
            src/AppUI.cpp

IMGUI_CORE_SRCS = libs/imgui/imgui.cpp \
                  libs/imgui/imgui_draw.cpp \
                  libs/imgui/imgui_tables.cpp \
                  libs/imgui/imgui_widgets.cpp

IMGUI_BACKEND_SRCS = libs/imgui/imgui_impl_sdl2.cpp \
                     libs/imgui/imgui_impl_sdlrenderer2.cpp

COMMON_SRCS = $(CORE_SRCS) $(IMGUI_CORE_SRCS) $(IMGUI_BACKEND_SRCS)
COMMON_OBJS = $(COMMON_SRCS:%.cpp=build/%.o)

APP_MAIN_OBJ = build/src/main.o
TEST_OBJS = build/tests/test_hashmap.o $(COMMON_OBJS)

all: $(TARGET)

$(TARGET): $(APP_MAIN_OBJ) $(COMMON_OBJS)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@mkdir -p bin/data bin/assets
	@cp -r data/. bin/data/
	@cp -r assets/. bin/assets/
	@echo "=========================================================="
	@echo "Build Sukses! Jalankan aplikasi Kamus Hash dengan:"
	@echo "  ./bin/kamus_app"
	@echo "atau ketik: make run"
	@echo "=========================================================="

$(TEST_TARGET): $(TEST_OBJS)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

build/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	@./$(TARGET)

run-hashmap: $(TARGET)
	@./$(TARGET)

test: $(TEST_TARGET)
	@./$(TEST_TARGET) data/dictionary.csv

test-hashmap: test

test-all: test

clean:
	rm -rf bin build

.PHONY: all run run-hashmap test test-hashmap test-all clean
