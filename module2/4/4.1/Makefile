CC = gcc -std=c11
CFLAGS = -Wall -Wextra -Werror

SRC_DIR = .
SRC_FILES = $(wildcard $(SRC_DIR)/*.c)
TARGET = bin/app

all: build

build: $(SRC_FILES)
	mkdir -p bin
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC_FILES)

clean:
	rm -rf bin/ *.out *.o

style_check:
	clang-format -n *.c *.h

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem ./

rebuild: clean all
