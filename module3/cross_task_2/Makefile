# компилятор и флаги
CC = gcc
CFLAGS = -Wall -Wextra -Werror
LDFLAGS = -lrt

# файлы
SRC_FILES = main.c source.c

# цель
TARGET = bin/taxi

all: build

build: $(SRC_FILES)
	mkdir -p bin
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC_FILES) $(LDFLAGS)

clean:
	rm -rf bin/ report/ *.dSYM *.out *.o

style_check:
	clang-format -n *.c *.h

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem ./

rebuild: clean all
