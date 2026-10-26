CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -pedantic
SRC = $(wildcard ./src/*.c)
TARGET = engine3d
LIBS = -lm -lmingw32 -lSDL2main -lSDL2
TEST_TARGET = test_engine
TEST_SRC = ../tests/test_engine.c $(filter-out ./src/main.c,$(SRC))

.PHONY: build run test clean

build:
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)

run: build
	./$(TARGET) $(ARGS)

test:
	$(CC) $(CFLAGS) -I ./src -o $(TEST_TARGET) $(TEST_SRC) $(LIBS)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET).exe $(TEST_TARGET).exe
