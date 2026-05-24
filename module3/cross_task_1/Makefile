# компилятор и флаги
CC = gcc 
CFLAGS = -Wall -Wextra -Werror

# каталоги
SRC_DIR = .
TEST_DIR = tests


# файлы
SRC_FILES = $(wildcard $(SRC_DIR)/*.c)

# цель и тесты
TARGET1 = bin/client
TARGET2 = bin/server
TEST_TARGET = bin/test_runner

all: build

build: $(SRC_FILES)
	mkdir -p bin
	$(CC) $(CFLAGS) -o $(TARGET1) client.c source.c
	$(CC) $(CFLAGS) -o $(TARGET2) server.c source.c

clean:
	rm -rf bin/ report/ *.dSYM *.out *.o
	rm -rf report/ *.dSYM

style_check:
	clang-format -n  *.c *.h 

leaks_check:
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET)
	rm *.info

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem ./

rebuild: clean all