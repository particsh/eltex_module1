# компилятор и флаги
CC = gcc -std=c11
CFLAGS = -Wall -Wextra -Werror

# каталоги
SRC_DIR = .

# файлы
SRC_FILES = $(wildcard $(SRC_DIR)/*.c)

# цель
TARGET = bin/app

all: build 

build: $(SRC_FILES)
	mkdir -p bin
	touch test
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC_FILES)

clean:
	rm -rf bin/ report/ *.dSYM *.out *.o test
	rm -rf report/ *.dSYM

style_check:
	clang-format -n  *.c *.h 

leaks_check:
	touch test
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET)
	rm *.info test

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem --suppress=checkersReport ./

rebuild: clean all