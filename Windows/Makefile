CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -pedantic
SRC = $(wildcard ./src/*.c)
TARGET = engine3d
LIBS = -lm -lmingw32 -lSDL2main -lSDL2
TEST_TARGET = test_engine
TEST_SRC = ../tests/test_engine.c $(filter-out ./src/main.c,$(SRC))
# SDL2.dll next to engine3d.exe lets it open with a double click outside MSYS2.
SDL2_DLL = $(shell command -v SDL2.dll 2>/dev/null)

.PHONY: build run test clean

build:
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)
	@if [ -n "$(SDL2_DLL)" ] && [ ! -f SDL2.dll ]; then cp "$(SDL2_DLL)" . && echo "SDL2.dll copiada: o engine3d.exe ja abre com duplo clique"; fi

run: build
	./$(TARGET) $(ARGS)

test:
	$(CC) $(CFLAGS) -I ./src -o $(TEST_TARGET) $(TEST_SRC) $(LIBS)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET).exe $(TEST_TARGET).exe
