# Alteracoes

## Revisao do codigo final

### Hierarquia

- **Matrizes mundiais em uma unica passada top-down** (`UpdateComponentWorldMatrices`, em `geometry_operations.c`). Antes, cada objeto subia a cadeia ate a raiz varias vezes por frame (O(n*d), O(n^2) numa cadeia). Agora cada no e visitado uma vez (O(n)) e o resultado fica guardado em `transform.worldMatrix`, usado pelo pipeline, pelas luzes e pelas linhas de hierarquia. Numa cadeia de 1000 nos o calculo caiu de ~180 ms para ~0,2 ms com resultado identico.
- **Um transform por no**: o `Obj3D` deixou de ter um `Transform` proprio (que ficava sempre identidade e acrescentava um nivel a cada cadeia); ele recebe a matriz mundial do seu `ComponentNode`.
- **Papeis de animacao por cena**: os 33 papeis especificos das demos sairam de `abstract_data_types.h`; cada cena define o seu `enum` (o nucleo so conhece `COMPONENT_ROLE_NONE`). O braco mecanico deixou de reaproveitar papeis do humanoide.
- **Ordem dos filhos**: `AddComponentChild` insere no fim da lista, preservando a ordem de criacao na arvore do editor.
- Removidas funcoes sem uso, incluindo `GetTransformWorldRotation`, que somava angulos de Euler (incorreto para rotacoes em eixos diferentes).

### Quadros de movimento (7 cenas animadas)

- **Na janela 3D** (`motion_panel.c`): rotacao atual de cada junta animada em X/Y/Z e barra do eixo dominante; tecla `7` e `--no-motion-panel`.
- **Na janela do editor**: modo "Quadro de Movimento" com a arvore de juntas (animadas em laranja), MOVE/ROTATE/SCALE e sem criacao/remocao de figuras.

### Pipeline e renderizacao

- Nova ordem por objeto: transformacao -> descarte de faces de costas -> iluminacao (so dos triangulos visiveis) -> recorte no plano near -> projecao.
- **Recorte no plano near** (Sutherland-Hodgman): triangulos que cruzam o plano sao cortados em 1 ou 2 triangulos, em vez de sumirem inteiros.
- **Rasterizador** em modulo proprio (`rasterizer.c`): coordenadas inteiras com 1/16 de pixel e regra top-left. Eliminou os furos na aresta compartilhada entre triangulos (7 pixels na face do cubo).
- Matriz normal (inversa-transposta) calculada uma vez por objeto, e nao 4 vezes por triangulo.
- Cada objeto guarda 3 copias da malha em vez de 5.

### Importacao STL

- **Angulo de suavizacao (80 graus)**: arestas vivas (como as do cubo, 90 graus) mantem normais planas; superficies curvas continuam suaves.
- Erros de leitura retornam `NULL` em vez de encerrar o programa com `exit(-1)`.
- Sem argumentos, o programa abre `assets/monkey.stl` (o antigo `STLoutput.txt` nao existe mais).

### Organizacao e robustez

- Variaveis globais com nomes descritivos (`showNormals`, `useFlatShading`, `specularAmountInput`... no lugar de `debugKey1..4` e `slider1..3`).
- `deltaTime` limitado a 0,1 s (o primeiro frame e o arrastar da janela nao fazem a animacao saltar).
- `SDL_Init` so com video e timer.
- Makefiles: alvo `make test`, `make clean` funcionando no MSYS2, sem depender dos headers SDL copiados para `src/`.
- Testes automatizados em `tests/test_engine.c` (55 verificacoes).

### Metricas

As colunas do CSV continuam as mesmas, mas `prep_ms` agora mede a passada da hierarquia (matrizes mundiais + coleta das luzes). Os tempos de `update_ms` ficaram menores do que os registrados antes desta revisao.
