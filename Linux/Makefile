CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -pedantic
SRC = $(wildcard ./src/*.c)
TARGET = engine3d
LIBS = -lm -lSDL2
TEST_TARGET = test_engine
TEST_SRC = ../tests/test_engine.c $(filter-out ./src/main.c,$(SRC))

.PHONY: build run test clean

build:
	$(CC) $(CFLAGS) $(SRC) $(LIBS) -o $(TARGET)

run: build
	./$(TARGET) $(ARGS)

test:
	$(CC) $(CFLAGS) -I ./src $(TEST_SRC) $(LIBS) -o $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET) $(TEST_TARGET)
