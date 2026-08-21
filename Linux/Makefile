CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -pedantic
SRC = $(wildcard ./src/*.c)
TARGET = engine3d

build:
	$(CC) $(CFLAGS) $(SRC) -lm -lSDL2 -o $(TARGET)

run: build
	./$(TARGET) $(ARGS)

clean:
	rm -f $(TARGET)
