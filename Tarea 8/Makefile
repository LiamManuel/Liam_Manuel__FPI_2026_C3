CC ?= gcc
AR ?= ar

CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -g
CPPFLAGS ?= -Iinclude -Ithird_party/cJSON
VENDOR_CFLAGS ?= -std=c11 -O2

BUILD_DIR := build
BIN_DIR := bin
LIB := $(BUILD_DIR)/libbiblioteca.a
TEST_BIN := $(BIN_DIR)/biblioteca-pruebas
APP_BIN := $(BIN_DIR)/biblioteca

LIB_SRC := $(wildcard src/*.c)
LIB_OBJ := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(LIB_SRC))
CJSON_OBJ := $(BUILD_DIR)/cJSON.o

TEST_SRC := $(wildcard tests/*.c)
TEST_OBJ := $(patsubst tests/%.c,$(BUILD_DIR)/tests/%.o,$(TEST_SRC))

APP_OBJ := $(BUILD_DIR)/app/main.o

.PHONY: all test clean

all: $(LIB) $(TEST_BIN) $(APP_BIN)

$(BUILD_DIR) $(BIN_DIR) $(BUILD_DIR)/tests $(BUILD_DIR)/app:
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/%.o: tests/%.c | $(BUILD_DIR)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/app/%.o: app/%.c | $(BUILD_DIR)/app
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(CJSON_OBJ): third_party/cJSON/cJSON.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(VENDOR_CFLAGS) -c $< -o $@

$(LIB): $(LIB_OBJ) $(CJSON_OBJ)
	$(AR) rcs $@ $^

$(TEST_BIN): $(TEST_OBJ) $(LIB) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(TEST_OBJ) $(LIB) -o $@

$(APP_BIN): $(APP_OBJ) $(LIB) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(APP_OBJ) $(LIB) -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
