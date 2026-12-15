CXX := g++
CXXFLAGS := -std=c++26 -O2 -Wall -Wextra -Wpedantic -Iinclude -isystem third_party/stb
LDFLAGS := -lX11 -lGL -lpthread -lz
TEST_LDFLAGS := -lGL -lpthread -lz

WITH_LLAMA ?= 1

ifeq ($(WITH_LLAMA),1)
CXXFLAGS += -DENABLE_LLAMA_CPP -Ithird_party/llama.cpp/include -Ithird_party/llama.cpp/ggml/include
LLAMA_LIBS := \
	third_party/llama.cpp/build/src/libllama.a \
	third_party/llama.cpp/build/ggml/src/libggml.a \
	third_party/llama.cpp/build/ggml/src/libggml-cpu.a \
	third_party/llama.cpp/build/ggml/src/libggml-base.a \
	-fopenmp -ldl
LDFLAGS += $(LLAMA_LIBS)
TEST_LDFLAGS += $(LLAMA_LIBS)
endif

CORE_SRCS := \
	src/PlatformGL.cpp \
	src/RuntimeLogger.cpp \
	src/RoomLayoutEngine.cpp \
	src/PixelCanvas.cpp \
	src/PixelSprites.cpp \
	src/IsoSpriteBatch.cpp \
	src/Camera2D.cpp \
	src/MapEngine.cpp \
	src/CaseGenerator.cpp \
	src/CustomerAI.cpp \
	src/DialogueEngine.cpp \
	src/PhoneAudio.cpp \
	src/SaveSystem.cpp \
	src/SupportGame.cpp \
	src/SupportGameBuilder.cpp \
	src/GameRenderer.cpp \
	src/GameRendererHome.cpp

APP_SRCS := $(CORE_SRCS) src/PaletteShader.cpp src/WindowX11GL.cpp src/main.cpp
BUILDER_SRCS := $(CORE_SRCS) src/PaletteShader.cpp src/WindowX11GL.cpp src/builder_main.cpp
TEST_SRCS := $(CORE_SRCS) tests/test_game.cpp

.PHONY: all builder test windows clean

all: bin/pixel_support_desk bin/place_builder

builder: bin/place_builder

bin/pixel_support_desk: $(APP_SRCS)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) $(APP_SRCS) -o $@ $(LDFLAGS)

bin/place_builder: $(BUILDER_SRCS)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) $(BUILDER_SRCS) -o $@ $(LDFLAGS)

bin/pixel_support_desk.exe: $(APP_SRCS)
	@mkdir -p bin
	x86_64-w64-mingw32-g++ -std=c++23 -O2 -Wall -Wextra -Wpedantic -Iinclude $(APP_SRCS) -o $@ -mwindows -lopengl32 -lgdi32 -luser32 -lwinmm -static-libgcc -static-libstdc++

windows: bin/pixel_support_desk.exe

bin/test_suite: $(TEST_SRCS)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) -o $@ $(TEST_LDFLAGS)

test: bin/test_suite
	./bin/test_suite

clean:
	rm -rf bin
