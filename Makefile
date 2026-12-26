CC ?= gcc
MYSQL_CONFIG ?= mysql_config
CFLAGS ?= -std=c11 -Wall -Wextra
BUILD_DIR ?= /tmp/btl-nhom09
APP = $(BUILD_DIR)/btl_nhom9

.PHONY: all run clean
all: $(APP)

$(APP): $(wildcard src/*.c) include/app.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CFLAGS) -Iinclude $(wildcard src/*.c) $$($(MYSQL_CONFIG) --cflags --libs) -o "$@"

run: all
	"$(APP)" db.cnf

clean:
	$(RM) -r "$(BUILD_DIR)"
