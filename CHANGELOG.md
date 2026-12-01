# Alterações

## Tudo em um programa

- O **Scene Editor completo** abre em todas as cenas, inclusive nas 7 animadas: criação de formas e luzes, remoção, texturas, árvore e MOVE / ROTATE / SCALE. Nas cenas animadas a primeira junta já vem selecionada em ROTATE, e a etiqueta JUNTA ANIMADA indica as juntas que se movem.
- **Botões de cena** no editor (HUMANOID, ARM, EXCAVATOR, TURBINE, PLANETS, FERRIS, HAND, EDITOR) e teclas **F2 a F9** trocam de cena sem reiniciar (`ReplaceScene`, em `setup.c`). A troca acontece no laço principal, depois do tratamento de eventos, para a árvore antiga não ser liberada enquanto o editor ainda a percorre.
- **Duplo clique**: sem argumentos o programa abre o humanoide com as ligações pai-filho, o quadro de movimento e o Scene Editor. O `make build` copia a `SDL2.dll` para `Windows/`, então o `engine3d.exe` abre direto pelo Explorador de Arquivos.
- Testes: 64 verificações, incluindo a troca entre as 8 cenas.
- **Modelos STL sem o editor**: um STL aberto sozinho não tem movimento nem hierarquia, então o Scene Editor começa oculto (e a cruz de seleção some da janela 3D). `F1` mostra o editor; ao trocar para uma cena pelos botões ou F2 a F9 ele aparece automaticamente.

## Documentação

- README reescrito: sumário, galeria das 7 cenas animadas com o Scene Editor ao lado, quadros de movimento, editor, importação STL, opções, controles, diagrama do pipeline, módulos, métricas e testes.
- Capturas da própria engine em `docs/imagens/`.

## Revisão do código final

### Hierarquia

- **Matrizes mundiais em uma única passada top-down** (`UpdateComponentWorldMatrices`, em `geometry_operations.c`). Antes, cada objeto subia a cadeia até a raiz várias vezes por quadro (O(n·d), O(n²) numa cadeia). Agora cada nó é visitado uma vez (O(n)) e o resultado fica guardado em `transform.worldMatrix`, usado pelo pipeline, pelas luzes e pelas linhas da hierarquia. Numa cadeia de 1000 nós o cálculo caiu de ~180 ms para ~0,2 ms, com resultado idêntico.
- **Um transform por nó**: o `Obj3D` deixou de ter um `Transform` próprio (que ficava sempre como identidade e acrescentava um nível a cada cadeia); ele recebe a matriz mundial do seu `ComponentNode`.
- **Papéis de animação por cena**: os 33 papéis específicos das demos saíram de `abstract_data_types.h`; cada cena define o seu `enum` (o núcleo só conhece `COMPONENT_ROLE_NONE`). O braço mecânico deixou de reaproveitar papéis do humanoide.
- **Ordem dos filhos**: `AddComponentChild` insere no fim da lista, preservando a ordem de criação na árvore do editor.
- Removidas funções sem uso, incluindo `GetTransformWorldRotation`, que somava ângulos de Euler (incorreto para rotações em eixos diferentes).

### Quadros de movimento (7 cenas animadas)

- **Na janela 3D** (`motion_panel.c`): rotação atual de cada junta animada em X/Y/Z e barra do eixo dominante; tecla `7` e `--no-motion-panel`.
- **Na janela do editor**: modo "Quadro de Movimento" com a árvore de juntas (animadas em laranja), MOVE/ROTATE/SCALE e sem criação ou remoção de figuras.

### Pipeline e renderização

- Nova ordem por objeto: transformação → descarte de faces de costas → iluminação (só dos triângulos visíveis) → recorte no plano near → projeção.
- **Recorte no plano near** (Sutherland-Hodgman): triângulos que cruzam o plano são cortados em 1 ou 2 triângulos, em vez de sumirem inteiros.
- **Rasterizador** em módulo próprio (`rasterizer.c`): coordenadas inteiras com 1/16 de pixel e regra top-left. Eliminou os furos na aresta compartilhada entre triângulos (7 pixels na face do cubo).
- Matriz normal (inversa-transposta) calculada uma vez por objeto, e não 4 vezes por triângulo.
- Cada objeto guarda 3 cópias da malha em vez de 5.

![Comparação do rasterizador antes e depois](docs/imagens/rasterizador_antes_depois.png)

### Importação STL

- **Ângulo de suavização (80°)**: arestas vivas (como as do cubo, 90°) mantêm normais planas; superfícies curvas continuam suaves.
- Erros de leitura retornam `NULL` em vez de encerrar o programa com `exit(-1)`.
- Sem argumentos, o programa abre `assets/monkey.stl` (o antigo `STLoutput.txt` não existe mais).

### Organização e robustez

- Variáveis globais com nomes descritivos (`showNormals`, `useFlatShading`, `specularAmountInput`... no lugar de `debugKey1..4` e `slider1..3`).
- `deltaTime` limitado a 0,1 s (o primeiro quadro e o arrastar da janela não fazem a animação saltar).
- `SDL_Init` só com vídeo e timer.
- Makefiles: alvo `make test`, `make clean` funcionando no MSYS2, sem depender dos headers SDL copiados para `src/`.
- Testes automatizados em `tests/test_engine.c` (55 verificações).

### Métricas

As colunas do CSV continuam as mesmas, mas `prep_ms` agora mede a passada da hierarquia (matrizes mundiais e coleta das luzes). Os tempos de `update_ms` ficaram menores do que os registrados antes desta revisão.
