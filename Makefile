CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude
LDFLAGS = -Llib -lraylib -lm -ldl -lpthread -lGL -lrt -lX11

SRC = $(wildcard src/**/*.c) src/*.c

TEST_SRC = $(wildcard tests/*.c)

GAME_TARGET = build/rts
TEST_TARGET = test_runner
DATA_VALIDATE_TARGET = build/data_validate

# --- Default target ---
all: $(GAME_TARGET)

# --- Game build ---
$(GAME_TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(GAME_TARGET)

# --- Run game ---
run: $(GAME_TARGET)
	./$(GAME_TARGET)

# --- Test build ---
$(TEST_TARGET): $(TEST_SRC) $(SRC)
	$(CC) $(CFLAGS) $(TEST_SRC) src/game/*.c src/input/input.c src/render/*.c src/core/building.c src/core/command.c src/core/coords.c src/core/gamestate.c src/core/map.c src/core/map_io.c src/core/pathfinding.c src/core/player.c src/core/preview_projection.c src/core/resource.c src/core/sim_rng.c src/core/sim_signature.c src/core/slot_reservations.c src/core/text_box.c src/core/unit.c src/data/*.c $(LDFLAGS) -o $(TEST_TARGET)

# --- Run tests ---
test: $(TEST_TARGET)
	./$(TEST_TARGET)

# --- Validate data files ---
$(DATA_VALIDATE_TARGET): tools/data_validate.c src/data/*.c
	$(CC) $(CFLAGS) tools/data_validate.c src/data/*.c -o $(DATA_VALIDATE_TARGET)

validate-data: $(DATA_VALIDATE_TARGET)
	./$(DATA_VALIDATE_TARGET)

# --- Clean ---
clean:
	rm -f $(GAME_TARGET) $(TEST_TARGET)
# 	find src -name "*.o" -delete
# 	find src -name "*.d" -delete
