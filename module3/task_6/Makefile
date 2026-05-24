# компилятор и флаги
CC = gcc -std=c11
CFLAGS = -Wall -Wextra -Werror

# каталоги
SRC_DIR = .

# файлы
SRC_FILES = $(wildcard $(SRC_DIR)/*.c)

# цель
TARGET1 = bin/server
TARGET2 = bin/client

all: build 

build: $(SRC_FILES)
	mkdir -p bin
	$(CC) $(CFLAGS) -o $(TARGET1) server.c source.c
	$(CC) $(CFLAGS) -o $(TARGET2) client.c source.c

clean:
	rm -rf bin/ report/ *.dSYM *.out *.o
	rm -rf report/ *.dSYM

style_check:
	clang-format -n  *.c *.h 

leaks_check:
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET1)
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET2) 10
	rm *.info

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem --suppress=checkersReport ./

rebuild: clean all