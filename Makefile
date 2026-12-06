CXX_CANDIDATES := g++ clang++
CXX            := $(firstword $(foreach c,$(CXX_CANDIDATES),$(if $(shell command -v $(c) 2>/dev/null),$(c),)))
ifeq ($(CXX),)
CXX := g++
endif

CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude
SANFLAGS := -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer

PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin

BUILD_DIR := build
BIN_DIR   := $(BUILD_DIR)/bin
OBJ_DIR   := $(BUILD_DIR)/obj

SAN_DIR     := $(BUILD_DIR)/san
SAN_BIN_DIR := $(SAN_DIR)/bin
SAN_OBJ_DIR := $(SAN_DIR)/obj

CORE_SRCS := src/bit_reader.cpp src/bit_writer.cpp src/huffman.cpp src/codec.cpp
CORE_OBJS := $(patsubst src/%.cpp,$(OBJ_DIR)/%.o,$(CORE_SRCS))
SAN_CORE_OBJS := $(patsubst src/%.cpp,$(SAN_OBJ_DIR)/%.o,$(CORE_SRCS))

CLI_SRC := src/main.cpp
CLI_OBJ := $(OBJ_DIR)/main.o
CLI_BIN := $(BIN_DIR)/huff

SAN_CLI_OBJ := $(SAN_OBJ_DIR)/main.o
SAN_CLI_BIN := $(SAN_BIN_DIR)/huff

TEST_SRC := tests/test_codec.cpp
TEST_OBJ := $(OBJ_DIR)/test_codec.o
TEST_BIN := $(BIN_DIR)/test_codec

SAN_TEST_OBJ := $(SAN_OBJ_DIR)/test_codec.o
SAN_TEST_BIN := $(SAN_BIN_DIR)/test_codec

.PHONY: all deps test san install uninstall clean

all: $(CLI_BIN)

deps:
	@if command -v $(CXX) >/dev/null 2>&1 && $(CXX) -std=c++17 -x c++ -c /dev/null -o /dev/null 2>/dev/null; then \
		echo "Using C++17 compiler: $(CXX)"; \
	else \
		echo "No C++17 compiler found. Attempting automatic installation..."; \
		if command -v apt-get >/dev/null 2>&1; then \
			sudo apt-get update && sudo apt-get install -y build-essential make; \
		elif command -v dnf >/dev/null 2>&1; then \
			sudo dnf install -y gcc-c++ make; \
		elif command -v pacman >/dev/null 2>&1; then \
			sudo pacman -Sy --noconfirm base-devel; \
		elif command -v apk >/dev/null 2>&1; then \
			sudo apk add --no-cache g++ make musl-dev; \
		elif command -v brew >/dev/null 2>&1; then \
			brew install gcc make; \
		else \
			echo "Unsupported package manager. Please install a C++17 compiler (g++ or clang++) and make." >&2; \
			exit 1; \
		fi; \
	fi

$(CLI_BIN): $(CORE_OBJS) $(CLI_OBJ) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_BIN): $(CORE_OBJS) $(TEST_OBJ) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(OBJ_DIR)/%.o: src/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/test_codec.o: tests/test_codec.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(SAN_CLI_BIN): $(SAN_CORE_OBJS) $(SAN_CLI_OBJ) | $(SAN_BIN_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $^ -o $@

$(SAN_TEST_BIN): $(SAN_CORE_OBJS) $(SAN_TEST_OBJ) | $(SAN_BIN_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $^ -o $@

$(SAN_OBJ_DIR)/%.o: src/%.cpp | $(SAN_OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -c $< -o $@

$(SAN_OBJ_DIR)/test_codec.o: tests/test_codec.cpp | $(SAN_OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -c $< -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

san: $(SAN_TEST_BIN) $(SAN_CLI_BIN)
	./$(SAN_TEST_BIN)

install: deps $(CLI_BIN)
	@mkdir -p "$(BINDIR)"
	@if [ -w "$(BINDIR)" ]; then \
		install -m 0755 "$(CLI_BIN)" "$(BINDIR)/huff"; \
	else \
		sudo mkdir -p "$(BINDIR)" && sudo install -m 0755 "$(CLI_BIN)" "$(BINDIR)/huff"; \
	fi
	@echo "Installed to $(BINDIR)/huff"

uninstall:
	@if [ -w "$(BINDIR)/huff" ]; then \
		rm -f "$(BINDIR)/huff"; \
	else \
		sudo rm -f "$(BINDIR)/huff"; \
	fi

$(OBJ_DIR) $(BIN_DIR) $(SAN_OBJ_DIR) $(SAN_BIN_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)