CXX ?= g++
STD ?= -std=c++20
WARN ?= -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-unused-parameter
INCLUDES := -Iinclude
LIBS := -pthread

SRC := src/rng.cpp src/hash.cpp src/World.cpp src/kingdom.cpp src/economy.cpp \
       src/action.cpp src/ai.cpp src/diplomacy.cpp src/simulation.cpp \
       src/analytics.cpp src/pool.cpp src/cli.cpp

APP_SRC := src/main.cpp
TEST_SRC := tests/test_main.cpp
BENCH_SRC := tests/bench_main.cpp

BUILD := build
BIN := $(BUILD)/xtgame
TEST_BIN := $(BUILD)/xtgame_tests
BENCH_BIN := $(BUILD)/xtgame_bench

ifeq ($(OS),Windows_NT)
BIN := $(BUILD)/xtgame.exe
TEST_BIN := $(BUILD)/xtgame_tests.exe
BENCH_BIN := $(BUILD)/xtgame_bench.exe
endif

OBJS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(SRC))
DEPS := $(OBJS:.o=.d)

.PHONY: all run clean test debug release benchmark

all: release

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(STD) $(WARN) $(CXXFLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

$(BUILD):
ifeq ($(OS),Windows_NT)
	if not exist "$(BUILD)" mkdir "$(BUILD)"
else
	mkdir -p $(BUILD)
endif

$(BIN): $(OBJS) $(APP_SRC) | $(BUILD)
	$(CXX) $(STD) $(WARN) $(CXXFLAGS) $(INCLUDES) $(APP_SRC) $(OBJS) $(LIBS) -o $@

$(TEST_BIN): $(OBJS) $(TEST_SRC) | $(BUILD)
	$(CXX) $(STD) $(WARN) $(CXXFLAGS) $(INCLUDES) $(TEST_SRC) $(OBJS) $(LIBS) -o $@

$(BENCH_BIN): $(OBJS) $(BENCH_SRC) | $(BUILD)
	$(CXX) $(STD) $(WARN) $(CXXFLAGS) -O2 $(INCLUDES) $(BENCH_SRC) $(OBJS) $(LIBS) -o $@

debug: CXXFLAGS += -O0 -g
debug: $(BIN)

release: CXXFLAGS += -O2 -DNDEBUG
release: $(BIN)

run: $(BIN)
	$(BIN) --demo

test: CXXFLAGS += -O0 -g
test: $(TEST_BIN)
	$(TEST_BIN)

benchmark: $(BENCH_BIN)
	$(BENCH_BIN)

clean:
ifeq ($(OS),Windows_NT)
	rmdir /s /q "$(BUILD)" 2>nul || exit /b 0
else
	rm -rf $(BUILD)
endif

-include $(DEPS)
