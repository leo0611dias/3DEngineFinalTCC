# 3DEngine

Engine 3D em C, com renderização inteiramente em software sobre SDL2, desenvolvida como Trabalho de Conclusão de Curso em Ciência da Computação. O foco é a **estrutura hierárquica pai-filho**: cada peça de um modelo articulado herda as transformações do pai, e a engine mostra isso em tempo real.

![Humanoide animado com o quadro de movimento na cena 3D e o Scene Editor ao lado](docs/imagens/demo_humanoide.png)

## Sumário

- [O que a engine faz](#o-que-a-engine-faz)
- [As 7 cenas animadas](#as-7-cenas-animadas)
- [Quadros de movimento](#quadros-de-movimento)
- [Scene Editor](#scene-editor)
- [Importação de modelos STL](#importação-de-modelos-stl)
- [Rasterizador sem furos](#rasterizador-sem-furos)
- [Como compilar e executar](#como-compilar-e-executar)
- [Opções de linha de comando](#opções-de-linha-de-comando)
- [Controles](#controles)
- [Arquitetura](#arquitetura)
- [Métricas](#métricas)
- [Testes](#testes)
- [Estrutura de pastas](#estrutura-de-pastas)

## O que a engine faz

- **Pipeline 3D próprio**, sem OpenGL ou Direct3D: matrizes de transformação, projeção perspectiva, recorte no plano near, descarte de faces de costas, z-buffer e rasterização de triângulos.
- **Hierarquia de componentes** em árvore (`parent`, `firstChild`, `nextSibling`), com as matrizes mundiais calculadas numa única passada da raiz para as folhas, em O(n).
- **Animação sem acúmulo de erro**: a cada quadro a pose é recomposta a partir da pose base, da animação da cena e do ajuste manual feito no editor.
- **Iluminação** direcional e pontual (Gouraud, com especular Blinn-Phong), **texturas BMP** com amostragem bilinear e interpolação com correção de perspectiva.
- **7 cenas animadas**, uma cena vazia para edição e importação de modelos **STL** (ASCII e binário).
- **Scene Editor** em uma segunda janela SDL2 e **quadros de movimento** que mostram cada junta se movendo.
- **Métricas** de cada etapa em CSV, capturas automáticas e **testes automatizados**.

## As 7 cenas animadas

Em todas as cenas o Scene Editor abre ao lado no modo **Quadro de Movimento**, e a opção `--show-hierarchy` desenha as ligações pai-filho (linhas amarelas).

### Humanoide

`--humanoid-demo` · 15 nós, profundidade 5. Tronco, cabeça, braços (braço → antebraço → mão) e pernas (coxa → canela → pé) em ciclo de caminhada.

![Humanoide](docs/imagens/demo_humanoide.png)

### Braço mecânico

`--arm-demo` · 7 nós, profundidade 6. Base, braço, antebraço, punho e duas garras que abrem e fecham.

![Braço mecânico](docs/imagens/demo_braco_mecanico.png)

### Escavadeira

`--excavator-demo` · 10 nós, profundidade 6. A torre gira sobre a esteira e leva junto lança, braço e caçamba.

![Escavadeira](docs/imagens/demo_escavadeira.png)

### Turbina eólica

`--turbine-demo` · 8 nós, profundidade 5. A nacele oscila e o rotor gira as três pás, que são filhas do rotor.

![Turbina eólica](docs/imagens/demo_turbina_eolica.png)

### Sistema planetário

`--planetary-demo` · 11 nós, profundidade 6. Nós vazios funcionam como pivôs de órbita: a Lua orbita a Terra, que orbita o Sol.

![Sistema planetário](docs/imagens/demo_sistema_planetario.png)

### Roda-gigante

`--ferris-wheel-demo` · 33 nós, profundidade 4. A roda gira e cada cabine compensa a rotação herdada para continuar na vertical.

![Roda-gigante](docs/imagens/demo_roda_gigante.png)

### Mão robótica

`--robot-hand-demo` · 18 nós, profundidade 6. Punho, palma e cinco dedos com três falanges cada, fechando em ondas.

![Mão robótica](docs/imagens/demo_mao_robotica.png)

## Quadros de movimento

As sete cenas animadas mostram o movimento das juntas em dois lugares:

| Onde | O que mostra |
|---|---|
| **Janela 3D** (canto superior esquerdo) | Cada junta animada com a rotação atual em X, Y e Z, em graus, em relação à pose base, e uma barra do eixo que mais se move. A junta selecionada no editor fica destacada. Tecla `7` mostra ou oculta; `--no-motion-panel` inicia oculto. |
| **Janela do editor** (modo Quadro de Movimento) | Árvore da hierarquia, com as juntas animadas marcadas em laranja, e os controles MOVE / ROTATE / SCALE da junta selecionada. Os filhos herdam o movimento. Nessas cenas o editor não cria nem apaga figuras. |

## Scene Editor

`--editor-scene` abre uma cena vazia. Pelo editor é possível criar formas (quadrado, retângulo, esfera e polígono), adicionar luzes direcionais e pontuais, selecionar nós na árvore, mover, girar e escalar, aplicar ou remover texturas do catálogo e apagar subárvores. Cada forma nova é criada como filha do nó selecionado.

![Scene Editor com formas encadeadas, texturas e uma luz pontual](docs/imagens/editor_cena.png)

## Importação de modelos STL

Qualquer arquivo `.stl` (ASCII ou binário) pode ser aberto passando o caminho como argumento. As normais dos vértices são calculadas agrupando posições iguais com uma tabela hash espacial; faces com mais de 80° entre si mantêm a aresta viva, então superfícies curvas ficam suaves e quinas (como as de um cubo) continuam retas.

```bash
./engine3d.exe assets/smoothMonkey.stl
```

![Modelo STL importado com o Scene Editor](docs/imagens/modelo_stl.png)

## Rasterizador sem furos

Os vértices são convertidos para coordenadas inteiras com precisão de 1/16 de pixel e o rasterizador segue a **regra top-left**: um pixel exatamente sobre a aresta comum de dois triângulos pertence a um só deles. A comparação abaixo mostra a face de um cubo antes e depois dessa correção e do ângulo de suavização das normais.

![Comparação do rasterizador antes e depois](docs/imagens/rasterizador_antes_depois.png)

## Como compilar e executar

### Windows (MSYS2 UCRT64)

Instale o compilador e a SDL2 uma única vez, no terminal **MSYS2 UCRT64**:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2 make
```

Depois, dentro da pasta do projeto:

```bash
cd Windows
make build
./engine3d.exe --robot-hand-demo --show-hierarchy
```

Também é possível compilar pelo PowerShell com `./build.ps1 --humanoid-demo`, desde que o GCC do MSYS2 esteja no PATH.

### Linux

```bash
sudo apt install build-essential libsdl2-dev
cd Linux
chmod +x build.sh
./build.sh --robot-hand-demo --show-hierarchy
```

### Versão portátil

Para rodar sem compilador, mantenha juntos `engine3d.exe`, `SDL2.dll` e a pasta `assets/`.

Sem argumentos, o programa abre `assets/monkey.stl`.

## Opções de linha de comando

| Opção | Efeito |
|---|---|
| `caminho.stl` | Abre um modelo STL |
| `--editor-scene` | Cena vazia para o Scene Editor |
| `--hierarchy-demo` | Clona o modelo carregado como dois filhos |
| `--humanoid-demo`, `--arm-demo`, `--excavator-demo`, `--turbine-demo`, `--planetary-demo`, `--ferris-wheel-demo`, `--robot-hand-demo` | Cenas animadas |
| `--show-hierarchy` | Desenha as ligações pai-filho |
| `--no-editor` | Não abre a janela do editor |
| `--no-motion-panel` | Inicia com o quadro de movimento da janela 3D oculto |
| `--metrics-log ARQUIVO` | Grava as métricas em CSV |
| `--auto-screenshot-ms TEMPO` | Salva uma captura BMP após o tempo indicado |
| `--auto-exit-ms TEMPO` | Fecha o programa após o tempo indicado |
| `--help`, `-h` | Mostra a ajuda |

## Controles

| Tecla | Ação |
|---|---|
| `W` / `S` | Gira no eixo X |
| `A` / `D` | Gira no eixo Y |
| Setas | Move nos eixos X e Y |
| `Q` / `E` | Aproxima e afasta |
| `Shift` + as teclas acima | Aplica na junta selecionada em vez da raiz |
| `Tab` / `Shift+Tab` | Seleciona o próximo / anterior nó |
| `Home` | Seleciona a raiz |
| `Delete` | Apaga a subárvore selecionada (só no Scene Editor) |
| `F1` | Mostra ou oculta a janela do editor |
| `1` / `2` / `3` / `4` | Normais / centros dos triângulos / wireframe / sombreamento flat |
| `5` | Alterna o modo de renderização (sombreado, sem luz, wireframe, vértices) |
| `6` | Ligações pai-filho |
| `7` | Quadro de movimento na janela 3D |
| `Z`/`X`, `C`/`V`, `B`/`N` | Ajustam brilho especular, limiar especular e clareamento das sombras |
| `P` | Captura de tela (BMP) |
| `Esc` | Fecha o programa |

No editor, clique nos nós da árvore para selecioná-los e use a roda do mouse para rolar a lista.

## Arquitetura

### Um quadro, do teclado ao pixel

```mermaid
flowchart LR
    A["Entrada<br/>teclado e editor"] --> B["Pose de cada nó<br/>base + animação + ajuste"]
    B --> C["Matrizes mundiais<br/>passada top-down O(n)"]
    C --> D["Espaço da câmera<br/>vértices e normais"]
    D --> E["Descarte de<br/>faces de costas"]
    E --> F["Iluminação<br/>Gouraud"]
    F --> G["Recorte no plano near<br/>e projeção"]
    G --> H["Rasterização<br/>z-buffer e top-left"]
    H --> I["Quadro de movimento<br/>e sobreposições"]
```

### Hierarquia

Cada nó guarda posição, rotação e escala locais. A matriz local é `M_local = T · Rz · Ry · Rx · S`, e a matriz mundial de cada nó é obtida a partir da do pai:

```text
M_mundial(filho) = M_mundial(pai) × M_local(filho)
```

A função `UpdateComponentWorldMatrices` percorre a árvore uma única vez, da raiz para as folhas, e guarda o resultado em cada nó. Por isso girar o ombro do humanoide move também o antebraço e a mão, e girar a órbita da Terra leva a Lua junto.

### Módulos (`Windows/src`, idêntico a `Linux/src`)

| Arquivo | Responsabilidade |
|---|---|
| `main.c` | Argumentos de linha de comando e laço principal |
| `setup.c` | Projeção perspectiva e construção da cena |
| `update.c` | Pose, hierarquia, pipeline por objeto e métricas |
| `render.c` | Montagem do quadro, sobreposições e capturas |
| `rasterizer.c` | Rasterização de triângulos e sombreamento por pixel |
| `geometry_operations.c` | Matrizes, matriz normal, passada da hierarquia, descarte, recorte e projeção |
| `abstract_data_types.c` | Tipos da engine e operações da árvore (inserir, remover, percorrer) |
| `scene_lighting.c` | Luzes direcionais e pontuais |
| `import_mesh.c` | Leitura de STL e cálculo das normais |
| `shape_factory.c`, `scene_primitives.c` | Malhas procedurais (formas do editor, cuboides, octaedros) |
| `texture_assets.c` | Catálogo de texturas BMP e amostragem bilinear |
| `hierarchy_editor.c`, `scene_editing.c` | Scene Editor e quadro de movimento do editor |
| `motion_panel.c`, `ui_text.c` | Quadro de movimento da janela 3D e fonte bitmap |
| `scene_registry.c` e `*_scene.c` | Tabela das cenas e as sete cenas animadas |

## Métricas

Com `--metrics-log arquivo.csv` a engine grava, a cada meio segundo:

| Coluna | Significado |
|---|---|
| `time_ms`, `fps` | Instante e quadros por segundo |
| `visible_triangles`, `total_triangles` | Triângulos desenhados e total da cena |
| `rasterized_pixels` | Pixels que passaram no teste de profundidade |
| `update_ms`, `render_ms` | Tempo de atualização e de renderização do quadro |
| `prep_ms` | Passada da hierarquia (matrizes mundiais) e coleta das luzes |
| `geo_ms`, `visibility_ms`, `lighting_ms`, `projection_ms` | Etapas do pipeline por objeto |

## Testes

```bash
cd Windows   # ou: cd Linux
make test
```

São 55 verificações em `tests/test_engine.c`: ordem das transformações, passada da hierarquia, operações da árvore (incluindo recusa de ciclos), matriz normal, recorte no plano near, rasterizador sem furos nem sobreposição, importação STL e o movimento das juntas das 7 cenas. A saída esperada termina com `0 falhas`.

## Estrutura de pastas

```text
Projeto_Engine3D_TCC/
├── Windows/
│   ├── src/          código-fonte (a subpasta SDL2/ não é usada pelo build)
│   ├── assets/       modelos STL e texturas BMP
│   ├── Makefile      make build | make run | make test | make clean
│   └── build.ps1
├── Linux/            mesma estrutura, com build.sh
├── tests/            testes automatizados
├── docs/imagens/     capturas usadas neste README
├── CHANGELOG.md      registro das alterações
└── README.md
```

As alterações da revisão mais recente estão em [CHANGELOG.md](CHANGELOG.md).
