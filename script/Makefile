CC:=clang
CFLAGS:=
LIBS:=
SRC:=compiler.c lexer.c parser.c
DEPS:=common.h lexer.h ../main.h parser.h
TARGET:=compiler

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC) $(DEPS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)

clean:
	rm -rf $(TARGET)
