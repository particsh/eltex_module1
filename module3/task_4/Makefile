# компилятор и флаги
CC = gcc -std=c11
CFLAGS = -Wall -Wextra -Werror

# каталоги
SRC_DIR = .

# файлы
SRC_FILES = $(wildcard $(SRC_DIR)/*.c)

# цель
TARGET = bin/app

all: build test

build: $(SRC_FILES)
	mkdir -p bin
	$(CC) $(CFLAGS) -o bin/program1 ./programs/program1.c
	$(CC) $(CFLAGS) -o bin/program2 ./programs/program2.c
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC_FILES)

clean:
	rm -rf bin/ report/ *.dSYM *.out *.o
	rm -rf report/ *.dSYM

style_check:
	clang-format -n  *.c *.h ./programs/*.c

leaks_check:
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET)
	valgrind --tool=memcheck --leak-check=yes ./$(bin/program1) 1 2 3
	valgrind --tool=memcheck --leak-check=yes ./$(bin/program2) 1 2 3
	rm *.info

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem --suppress=checkersReport ./

rebuild: clean all