# компилятор и флаги
CC = gcc 
CFLAGS = -Wall -Wextra -Werror

# каталоги
SRC_DIR = .

# файлы
SRC_FILES = $(wildcard $(SRC_DIR)/*.c)

# цель
TARGET1 = bin/client
TARGET2 = bin/server

all: build 

build: $(SRC_FILES)
	mkdir -p bin
	$(CC) $(CFLAGS) -o $(TARGET1) tcp_client.c
	$(CC) $(CFLAGS) -o $(TARGET2) tcp_server.c

clean:
	rm -rf bin/ report/ *.dSYM *.out *.o
	rm -rf report/ *.dSYM

style_check:
	clang-format -n  *.c 

leaks_check:
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET1)
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET2)
	rm *.info

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem --suppress=checkersReport ./

rebuild: clean all