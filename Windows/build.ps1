$ErrorActionPreference = "Stop"

$gcc = Get-Command gcc -ErrorAction SilentlyContinue
if (-not $gcc) {
    Write-Host "GCC nao encontrado no PATH. Instale MSYS2/MinGW-w64 ou adicione o GCC ao PATH."
    exit 1
}

& gcc -std=c99 -O2 -Wall -Wextra -pedantic -I ./src -o engine3d ./src/*.c -L ./src/lib -lm -lmingw32 -lSDL2main -lSDL2

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if ($args.Count -gt 0) {
    & .\engine3d.exe @args
} else {
    & .\engine3d.exe
}
