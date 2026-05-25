CC = gcc -std=c11
CFLAGS = -Wall -Wextra -Werror

TARGET = bin/app
LIB = bin/libcontact_list.so

all: build

build: $(TARGET)

$(LIB): source.c header.h ../../4/4.1/source.c ../../4/4.1/header.h
	mkdir -p bin
	$(CC) $(CFLAGS) -fPIC -shared source.c -o $(LIB)

$(TARGET): main.c header.h $(LIB)
	$(CC) $(CFLAGS) main.c -Lbin -lcontact_list -Wl,-rpath,'$$ORIGIN' -o $(TARGET)

clean:
	rm -rf bin/ *.out *.o *.so

style_check:
	clang-format -n *.c *.h

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem ./

rebuild: clean all
