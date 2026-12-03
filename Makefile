BUILD_DIR := build
GRAPHIC_DIR := third_party/graphic_layer
GRAPHIC_LIB := $(GRAPHIC_DIR)/build/graphic_layer.a

SRC := $(wildcard src/*.cpp)
OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/src/%.o,$(SRC))
OBJ_NAME := $(BUILD_DIR)/main

CC := g++
COMPILER_FLAGS := -std=c++20 -g -O0 -Wall -Wextra -Iinclude -I$(GRAPHIC_DIR)/include
LINKER_FLAGS := -lSDL2 -lSDL2_image -lSDL2_ttf -lSDL2_mixer

.PHONY: all clean graphic_lib

all: $(OBJ_NAME)

graphic_lib:
	$(MAKE) -C $(GRAPHIC_DIR) lib

$(OBJ_NAME): $(OBJS) graphic_lib
	mkdir -p $(dir $@)
	$(CC) $(OBJS) $(COMPILER_FLAGS) $(GRAPHIC_LIB) $(LINKER_FLAGS) -o $@

$(BUILD_DIR)/src/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CC) $(COMPILER_FLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)