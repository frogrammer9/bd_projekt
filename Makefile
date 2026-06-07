CC ?= clang
CFLAGS = -Wall -Wextra -std=c23 -I./src -Wpedantic -D_DEFAULT_SOURCE
LDFLAGS = -lsqlite3 -luuid

SRC_DIR = src
BUILD_DIR = build

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

TARGET = webserver

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	@rm -rf $(BUILD_DIR)
	
distclean: clean
	@rm -fr $(TARGET)

run: $(TARGET)
	./$(TARGET)

help:
	@echo "help:		print this message"
	@echo "run:		build and run the target"
	@echo "clean:		remove build artifacts"
	@echo "distclean:	remove generated files"

.PHONY: all clean distclean help run
