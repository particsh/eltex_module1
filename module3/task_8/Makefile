# компилятор и флаги
CC = gcc -std=c11
CFLAGS = -Wall -Wextra -Werror

# каталоги
SRC_DIR = .

# файлы
SRC_FILES = $(wildcard $(SRC_DIR)/*.c)

# цель
TARGET1 = bin/producer
TARGET2 = bin/consumer

all: build 

build: $(SRC_FILES)
	mkdir -p bin
	touch test
	$(CC) $(CFLAGS) -o $(TARGET1) producer.c source.c
	$(CC) $(CFLAGS) -o $(TARGET2) consumer.c source.c

clean:
	rm -rf bin/ report/ *.dSYM *.out *.o test
	rm -rf report/ *.dSYM

style_check:
	clang-format -n  *.c *.h 

leaks_check:
	touch test
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET1) test
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET2) test
	valgrind --tool=memcheck --leak-check=yes ./$(TARGET2) test
	rm *.info test

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem --suppress=checkersReport ./

rebuild: clean all