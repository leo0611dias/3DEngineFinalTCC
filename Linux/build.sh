#!/bin/sh
set -eu

if ! command -v gcc >/dev/null 2>&1; then
    echo "GCC nao encontrado no PATH. Instale build-essential/gcc."
    exit 1
fi

gcc -std=c99 -O2 -Wall -Wextra -pedantic ./src/*.c -lm -lSDL2 -o engine3d

if [ "$#" -gt 0 ]; then
    ./engine3d "$@"
else
    ./engine3d
fi
