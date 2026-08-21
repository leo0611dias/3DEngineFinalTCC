CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -pedantic -I ./src
SRC = $(wildcard ./src/*.c)
TARGET = engine3d

build:
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) -L ./src/lib -lm -lmingw32 -lSDL2main -lSDL2

run: build
	./$(TARGET) $(ARGS)

clean:
	del /Q $(TARGET).exe 2>NUL || exit 0
