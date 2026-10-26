# 3DEngine

Engine 3D experimental desenvolvida em C com SDL2 para estudo de computacao grafica, transformacoes, iluminacao, texturas e estruturas hierarquicas pai-filho.

## Organizacao

- `Windows/src`: codigo C e headers para compilacao no Windows.
- `Linux/src`: copia identica do codigo para compilacao no Linux.
- `Windows/assets` e `Linux/assets`: modelos STL e texturas usados em tempo de execucao.
- `Windows/Makefile` e `Linux/Makefile`: compilacao (`make build`) e testes (`make test`).
- `Windows/build.ps1` e `Linux/build.sh`: scripts de compilacao e execucao.
- `tests/test_engine.c`: testes automatizados do nucleo (matrizes, hierarquia, recorte, rasterizador, importador STL e animacoes).

Os arquivos STL e BMP em `assets` sao dependencias de execucao. Fotos, videos, capturas e relatorios nao fazem parte do projeto-fonte.

## Windows com MSYS2 UCRT64

Instale o compilador e a SDL2 uma unica vez, no terminal MSYS2 UCRT64:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2 make
```

Depois, dentro da pasta do projeto:

```bash
cd Windows
make build
./engine3d.exe --editor-scene
```

Para abrir a mao robotica com a arvore hierarquica:

```bash
./engine3d.exe --robot-hand-demo --show-hierarchy
```

Sem argumentos, o programa abre o modelo `assets/monkey.stl`.

## Linux

Instale GCC, Make e SDL2 de desenvolvimento (por exemplo `sudo apt install build-essential libsdl2-dev`). Depois execute:

```bash
cd Linux
chmod +x build.sh
./build.sh --editor-scene
```

Para a mao robotica:

```bash
./build.sh --robot-hand-demo --show-hierarchy
```

## Testes

```bash
cd Windows   # ou cd Linux
make test
```

A saida esperada termina com `0 falhas`.

## Cenas animadas

```text
--humanoid-demo
--arm-demo
--excavator-demo
--turbine-demo
--planetary-demo
--ferris-wheel-demo
--robot-hand-demo
```

Nas sete cenas animadas aparecem dois quadros de movimento:

- **Na janela 3D**: lista de cada junta animada com a rotacao atual em X, Y e Z (graus em relacao a pose base) e uma barra do eixo que mais se move. A junta selecionada no editor fica destacada. Tecla `7` mostra/oculta; `--no-motion-panel` inicia oculto.
- **Na janela do editor**: arvore das juntas (as animadas em laranja) e os controles MOVE / ROTATE / SCALE da junta selecionada. Os filhos herdam o movimento pela hierarquia. Nessas cenas o editor nao cria nem apaga figuras.

## Controles

```text
W/S       rotacao no eixo X
A/D       rotacao no eixo Y
Setas     movimento nos eixos X/Y
Q/E       aproximacao e afastamento
Shift     aplica W/A/S/D/setas/Q/E na junta selecionada em vez da raiz
Tab       seleciona o proximo no (Shift+Tab: anterior)
Home      seleciona a raiz
F1        mostra/oculta a janela do editor
1         normais        2  centros dos triangulos
3         wireframe      4  sombreamento flat
5         modo de render 6  ligacoes pai-filho
7         quadro de movimento na janela 3D
P         captura de tela (BMP)
Esc       fecha a janela
```

## Estrutura tecnica

Cada componente possui uma transformacao local e referencias para `parent`, `firstChild` e `nextSibling`. A cada frame:

1. a pose de cada no e recomposta: pose base + animacao da cena + ajuste manual do editor;
2. as matrizes mundiais sao calculadas numa unica passada da raiz para as folhas, em O(n):

```text
M_world_child = M_world_parent * M_local_child
```

3. cada malha e levada ao espaco da camera, os triangulos de costas sao descartados, os visiveis sao iluminados (Gouraud), recortados contra o plano near e projetados;
4. o rasterizador usa coordenadas inteiras com precisao de 1/16 de pixel e a regra top-left, de modo que triangulos vizinhos nao deixam furos nem desenham o mesmo pixel duas vezes.

O editor permite criar shapes, selecionar nos, mover, rotacionar, escalar, adicionar luzes e aplicar ou remover texturas do catalogo de assets.

## Execucao sem MSYS2

Para distribuir a versao ja compilada, mantenha juntos:

```text
engine3d.exe
SDL2.dll
assets/
```

O compilador nao e necessario para executar essa versao. Ele so e necessario para recompilar o codigo-fonte.
