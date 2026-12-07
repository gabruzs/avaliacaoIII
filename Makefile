CC ?= cc
BISON ?= bison
FLEX ?= flex
PYTHON ?= python3
CPPFLAGS += -D_POSIX_C_SOURCE=200809L
LDLIBS += -lm
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2

BUILD := build
TARGET := $(BUILD)/linguagem

.PHONY: all test clean

all: $(TARGET)

$(BUILD):
	mkdir -p $@

$(BUILD)/parser.c $(BUILD)/parser.h &: src/parser.y | $(BUILD)
	$(BISON) -Wall -Werror --defines=$(BUILD)/parser.h --output=$(BUILD)/parser.c $<

$(BUILD)/lexer.c: src/lexer.l $(BUILD)/parser.h | $(BUILD)
	$(FLEX) --outfile=$@ $<

$(TARGET): src/main.c src/runtime.c src/runtime.h $(BUILD)/parser.c $(BUILD)/lexer.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -Isrc -I$(BUILD) $(LDFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

test: $(TARGET)
	$(PYTHON) tests/test_language.py $(TARGET)

clean:
	$(RM) -r $(BUILD)
