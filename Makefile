CC ?= clang
CFLAGS = -Wall -Wextra -std=c23 -I./src -Wpedantic -D_DEFAULT_SOURCE -g -O0
LDFLAGS = -lsqlite3 -luuid

SRC_DIR = src
BUILD_DIR = build

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

TARGET = webserver
DB = webserver.db

.PHONY: all clean distclean help run db build

all: $(TARGET) $(DB)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(DB):
	@sqlite3 $(DB) < $(SRC_DIR)/table.sql

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

build: $(TARGET)

db: $(DB)

clean:
	@rm -rf $(BUILD_DIR)
	
distclean: clean
	@rm -fr $(TARGET)
	@rm -fr $(DB)

run: $(TARGET) $(DB)
	./$(TARGET) --dbpath $(DB) --webpath web/

help:
	@echo "help:		print this message"
	@echo "run:		build and run the target"
	@echo "clean:		remove build artifacts"
	@echo "distclean:	remove generated files"
	@echo "db:		generate the database"
