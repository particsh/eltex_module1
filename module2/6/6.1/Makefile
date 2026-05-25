CC = gcc -std=c11
CFLAGS = -Wall -Wextra -Werror
AR = ar

TARGET = bin/app
LIB = bin/libcontact_list.a
OBJ = bin/source.o

all: build

build: $(TARGET)

$(OBJ): source.c header.h ../../4/4.1/source.c ../../4/4.1/header.h
	mkdir -p bin
	$(CC) $(CFLAGS) -c source.c -o $(OBJ)

$(LIB): $(OBJ)
	$(AR) rcs $(LIB) $(OBJ)

$(TARGET): main.c header.h $(LIB)
	$(CC) $(CFLAGS) main.c -Lbin -lcontact_list -o $(TARGET)

clean:
	rm -rf bin/ *.out *.o *.a

style_check:
	clang-format -n *.c *.h

cpp_check:
	cppcheck --enable=all --suppress=missingIncludeSystem ./

rebuild: clean all
