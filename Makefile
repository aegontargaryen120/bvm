CC:=clang
CFLAGS:=-Wall -Wextra -Wpedantic -Werror -Wswitch-enum -pedantic -std=c11 -g -DDEBUG
LIBS:=
SRC:=main.c
DEPS:=main.h
TARGET:=vm

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC) $(DEPS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)

clean:
	rm -rf $(TARGET) $(TARGET).dSYM
