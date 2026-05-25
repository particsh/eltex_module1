CC = gcc -std=c11
CFLAGS = -Wall -Wextra -Werror
LDFLAGS = -ldl

TARGET = bin/app
PLUGIN_DIR = libs
PLUGIN_SRC = $(wildcard operations/*.c)
PLUGIN_LIBS = $(patsubst operations/%.c,$(PLUGIN_DIR)/lib%.so,$(PLUGIN_SRC))

all: build

build: $(TARGET) $(PLUGIN_LIBS)

$(TARGET): main.c source.c header.h
	mkdir -p bin
	$(CC) $(CFLAGS) main.c source.c -o $(TARGET) $(LDFLAGS)

$(PLUGIN_DIR)/lib%.so: operations/%.c
	mkdir -p $(PLUGIN_DIR)
	$(CC) $(CFLAGS) -fPIC -shared $< -o $@ -lm

clean:
	rm -rf bin/ $(PLUGIN_DIR) *.out *.o *.so

style_check:
	clang-format -n *.c *.h operations/*.c

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem ./

rebuild: clean all
