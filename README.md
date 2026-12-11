# Infraliminal — Trabalho Final de Computação Gráfica e Visualização I (INF01047)

## 1. Descrição da aplicação

Reimplementação de duas fases de puzzle em primeira pessoa inspirada no jogo *Superliminal*, em que o tamanho real dos objetos em cena é alterado proporcionalmente à distância em que são posicionados a partir da câmera (perspectiva forçada), mantendo o tamanho aparente constante na tela.

A aplicação é composta por uma sala com diversos objetos interativos, onde o jogador precisa utilizar a mecânica de alteração de escala para resolver o puzzle e alcançar a saída. A cena possui diferentes objetos, iluminação, sombras dinâmicas, colisões e movimentação em primeira pessoa.

## 2. Funcionalidade extra implementada

Conforme especificado no `SPEC.md`, foram implementadas duas funcionalidades extras de Computação Gráfica: Shadow Mapping Onidirecional (*Point Shadow Cube Maps* + PCF) e Ray Picking com perspectiva forçada.

O Shadow Mapping Onidirecional foi implementado em `src/shadow.cpp`, `src/shader_shadow_vertex.glsl`, `src/shader_shadow_fragment.glsl` e `src/shader_fragment.glsl`. Cada uma das duas luminárias possui um *framebuffer* acoplado a uma textura cúbica de ponto flutuante. A cada quadro, após toda a lógica de simulação, a cena é renderizada nas 6 direções (±X, ±Y, ±Z, abertura de 90°) de cada luminária utilizando `Matrix_Camera_View` e `Matrix_Perspective` de `include/matrices.h`. O *fragment shader* do passo de sombra grava a distância euclidiana normalizada entre o objeto e a luz.

No *fragment shader* principal, a sombra é avaliada radialmente em todas as direções com **Normal Offset Bias** e **Slope-Scaled Depth Bias** e suavizada por filtragem **PCF de 9 amostras** tridimensionais ao redor do vetor direção da luz. Pode ser alternada ao vivo com a tecla `L`.

O Ray Picking e Pouso com Volume na Perspectiva Forçada foi implementado em `src/grab.cpp`. O raio do cursor é construído diretamente a partir da base ortonormal da câmera (u, v, w), sem utilizar `gluUnProject` ou `glm::unProject`. Enquanto o objeto é carregado, o campo de visão (`fov`) é travado e a direção local na base da câmera é preservada para que o objeto permaneça exatamente sob o mesmo ponto da tela.

Para evitar que o objeto penetre na parede ou no piso ao crescer com a distância, calcula-se primeiro a distância tangente em forma fechada considerando a meia-extensão efetiva do objeto ao longo do raio e da normal da superfície atingida:

\[
d_{wall} = \frac{t_{hit}}{1 + r_{eff}/d_0}
\]

Em seguida, caso haja obstáculos laterais próximos, uma busca binária de 14 iterações recua a distância até que a AABB escalada do objeto fique livre de qualquer intersecção com a cena e com o jogador.

## 3. Contribuições de cada membro da dupla

**Daniel Gutschwager:** ficou responsável pelas regras e movimentação do personagem/mundo (M1), implementando os controles básicos como andar no WASD, camera de primeira pessoa com controle via mouse, colisão implementada no colisions.cpp e gravidade via Euler semi implicito (nova velocidade usada para atualizar a posição). Também desenvolveu a curva de Bezier e segunda câmera (M3), com implementação do movimento tridimensional via Bezier, camera look-at que orbita um objeto ou ponto fixo e algumas melhorias no picking. Na parte de assets e luz (M5), desenvolveu o Peao pelo Blender, Cubo e Dado via fotos como textura, Boneco por fotogramatura e luz por Blinn-Phong. Por fim, realizou os últimos ajustes de correção de bugs (M7), como texturas bugando quando esticadas e colisão travando ao andar e alterar tamanho.

**Leonardo Leites:** ficou responsável pela especificação inicial (M0), ideialização do que seria a ideia do projeot e desenvolvimento do prompt chute inicial. Na mecânica principal do jogo (M2), implementou o raio de ação de picking do mouse, "carregar" objetos, alterar escala baseado na distancia, rotação do objeto e colisão dos objetos. Também desenvolveu a implementação de sombra (M4), utilizando Shadow mapping omnidirecional (fontes de luz espalhando luz para todas as direções e partir disso são calculadas as sombras). Na fase (M6), ficou responsável pelo desenho principal do puzzle da fase, condição de vitoria e ajuste de dificuldade. Na parte de tombamento (M8), implementou a mecânica de tombar sobre a aresta, rolar (bola e peão), passo fixo da física e colisão por varredura. Por último, na segunda fase e fotogrametria (M9 e M10), idealizou uma nova fase e adicionou o boneco por fotogrametria na fase 2 para ficar coerente com a spec.

## 4. Utilização de ferramentas de IA

Utilizamos IA para nos auxiliar na criação de um plano de implementação que pudesse ser compartilhado entre a dupla. Esse plano foi seguido a risca por nós, utilizando as ferramentas de IA de cada integrante, para implantação e revisão.

O principal ganho na utilização de IA pela dupla foi sem dúvidas de tempo. Não haveria uma entrega de tal qualidade com o tempo necessário sem o uso das ferramentas. Além disso a implementação da mecânica principal (picking com perspectiva) foi essencial o uso da ferramenta. Desde a fase de implementação e implantação a IA foi utilizada pela dupla, tendo desempenhado um papel importante no desenvolvimento do trabalho.

Houve dois pontos apenas que causaram um pouco de retrabalho da dupla no uso da IA. O primeiro foi que, durante a execução dos planos de implementação, um dos agentes acabou preenchendo o Readme, mesmo sem ordem e a convenção adotada no plano fosse sem edição na spec e readme. E outro ponto foram as sombras da fase 2, onde o platô saiu sem a sombra aplicada.

O registro completo do uso de ferramentas de IA generativa e dos respectivos prompts encontra-se em [`PROMPTS.md`](PROMPTS.md).

## 5. Imagens do funcionamento da aplicação

Imagem 1: objetos com tamanhos reais diferentes e sombras dinâmicas.

![Fase 1: objetos com tamanhos reais diferentes e sombras dinâmicas](images/jogo-fase1.jpg)

Imagem 2: objeto sendo carregado, com a escala aumentada.

![Fase 2: objeto sendo carregado, com a escala e a folga sob o platô no HUD](images/jogo-fase2.jpg)

## 6. Manual de utilização da aplicação

O objetivo da fase é alcançar o corredor de saída elevado, cuja porta começa fechada.

Para abrir a porta da saída, aponte a mira central (`+`) para um dos objetos pegáveis da sala (dados, cubos mágicos, peões, bloco de tijolos ou coelho), segure o botão esquerdo do mouse para carregá-lo e mire em uma superfície distante para ampliar sua escala real mantendo o tamanho aparente na tela. Solte o objeto sobre o botão no piso. O botão mudará de vermelho (livre) ou laranja (objeto leve demais) para verde, abrindo a porta.

Como o vão da saída está longe do chão (acima da altura máxima de um pulo), utilize o próprio objeto grande posicionado sobre o botão e posicione um segundo objeto ao lado dele como primeiro degrau. Suba no primeiro objeto, salte para o objeto maior sobre o botão e, a partir dele, pule para dentro do corredor da saída até tocar o painel luminoso ao fundo.

### Controles (Teclado e Mouse)

| Entrada | Ação |
|---|---|
| **Mouse** | Olhar ao redor (câmera em 1ª pessoa) ou orbitar o objeto observado (câmera *look-at*) |
| **Botão esquerdo do mouse (segurar / soltar)** | Pegar o objeto sob a mira (*picking*) e soltá-lo com a nova escala na posição calculada |
| **Roda do mouse (*scroll*)** | Ajustar o alcance do objeto carregado (em 1ª pessoa com objeto na mão), dar *zoom* (em 1ª pessoa livre) ou ajustar o raio da órbita (na câmera *look-at*) |
| **`W` `A` `S` `D`** | Caminhar pelo cenário (1ª pessoa) ou orbitar continuamente o alvo pelo teclado (*look-at*) |
| **`Espaço`** | Pular (permitido quando apoiado no piso ou sobre um objeto sólido) |
| **`Q` / `E`** | Rotacionar o objeto carregado em torno do eixo Y |
| **`C`** | Alternar entre a câmera em 1ª pessoa e a câmera *look-at* (foca no objeto carregado ou no objeto da curva de Bézier) |
| **`V`** | Trocar o objeto observado pela câmera *look-at* |
| **`L`** | Ligar / desligar as sombras (*shadow mapping*) em tempo real |
| **`P` / `O`** | Alternar entre projeção perspectiva e projeção ortográfica |
| **`N`** | Reiniciar a fase (restaura objetos, porta, botão e jogador ao estado inicial) |
| **`H`** | Mostrar / ocultar o HUD e textos informativos na tela |
| **`R`** | Recarregar e recompilar os shaders GLSL em tempo de execução |
| **`TAB`** | Capturar / liberar o cursor do mouse na janela |
| **`ESC`** | Fechar a aplicação |

## 7. Compilação e execução da aplicação

As instruções detalhadas para cada sistema operacional também estão disponíveis em [`COMPILACAO.md`](COMPILACAO.md).

### Linux (CMake ou Makefile)

Dependências (Debian/Ubuntu):

```bash
sudo apt install build-essential cmake libgl1-mesa-dev libx11-dev \
  libxrandr-dev libxcursor-dev libxinerama-dev libxi-dev
```

Compilar e executar:

```bash
cmake -B build -S .
cmake --build build --target run
```

Ou diretamente com `make run`.

O executável é gerado em `bin/Linux/main` e precisa ser executado a partir dessa pasta, porque os shaders e os modelos são carregados por caminho relativo. O alvo `run` e o `make run` já fazem isso.

### Windows (CMake / MinGW / VSCode)

Na raiz do projeto:

```bash
cmake -B build-release -S . -DCMAKE_BUILD_TYPE=Release
```

Depois rode:

```bash
cmake --build build-release
```

Depois vá para a pasta e execute:

```bash
.\bin\Debug\main.exe
.\main.exe
```

## 8. Arquivos extras

Não há arquivos extra fora do repositório.

---

## Informações complementares

### Arquitetura do Projeto

```text
src/
  main.cpp                     Loop principal, inicialização OpenGL, callbacks e HUD
  scene.cpp / scene.h          Estrutura Instance, materiais, geometria da sala e objetos
  camera.cpp / camera.h        Câmera em 1ª pessoa (yaw/pitch) e câmera look-at (órbita esférica)
  player.cpp / player.h        Física do jogador (WASD, pulo, gravidade Euler semi-implícito)
  grab.cpp / grab.h            Picking por raio, perspectiva forçada e recuo de colisão
  collisions.cpp / collisions.h Testes de intersecção (Raio×AABB, AABB×AABB, Ponto×AABB, suporte)
  physics.cpp / physics.h      Gravidade e empilhamento dos objetos soltos
  level.cpp / level.h          Lógica do puzzle (botão de 3 estados, porta deslizante e vitória)
  bezier.cpp / bezier.h        Curva de Bézier cúbica para o objeto decorativo flutuante
  shadow.cpp / shadow.h        Shadow cube maps onidirecionais (FBO, 6 faces de 90° por luz)
  shader_vertex.glsl           Vertex shader principal (transformações e iluminação de Gouraud)
  shader_fragment.glsl         Fragment shader principal (Blinn-Phong, texturas procedurais e PCF)
  shader_shadow_vertex.glsl    Vertex shader do passo de distância do shadow cube map
  shader_shadow_fragment.glsl  Fragment shader que grava distância euclidiana normalizada até a luz
```

### Atendimento aos Requisitos Técnicos

1. **Malhas poligonais complexas:** cena composta pelo coelho de Stanford, peão de xadrez Staunton modelado por superfície de revolução com 48 segmentos e 5664 triângulo, luz pendente por revolução (cone), dado chanfrado, cubo mágico, esfera e caixas.

2. **Transformações geométricas controladas pelo usuário:** todas as matrizes `Model`, `View` e `Projection` utilizam exclusivamente `include/matrices.h`. O jogador translada objetos ao carregá-los, rotaciona-os com `Q`/`E` e altera sua escala uniforme `Matrix_Scale` proporcionalmente à distância de pouso:

\[
s(d) = s_0 \cdot \frac{d}{d_0}
\]

3. **Diferentes tipos de câmeras:** câmera livre em 1ª pessoa presa aos olhos do jogador e câmera *look-at* em coordenadas esféricas orbitando o objeto carregado ou qualquer objeto da cena (alternadas com `C` e `V`), com recuo automático contra as paredes da sala.

4. **Instâncias de objetos:** cada malha é carregada uma única vez na GPU e desenhada em múltiplas entradas de g_Instances com matrizes `Model` e materiais distintos (3 dados, 2 cubos mágicos, 2 peões de xadrez e dezenas de caixas).

5. **Testes de intersecção:** Raio X AABB (método das fatias / *slabs*), usado no *picking* de objetos sob a mira e no cálculo da distância de pouso do objeto carregado. AABB X AABB, resolução de colisão eixo a eixo do jogador contra paredes, porta e objetos, ativação do botão no piso, bloqueio de fechamento da porta sobre objetos/jogador e refinamento por busca binária do pouso na mecânica de escala. Ponto X AABB, detecção da caixa sólida que apoia os pés do jogador.

6. **Modelos de iluminação e interpolação:** modelo de **Blinn-Phong** com ambiente hemisférico e duas fontes de luz coerentes com a geometria das luminárias (fonte pontual central no teto e *spotlight* direcionado para baixo com borda suavizada por `smoothstep` na cúpula pendente). A cena combina interpolação de **Phong** (por fragmento, na maioria dos objetos e no primeiro peão) e interpolação de **Gouraud** (avaliada por vértice no *vertex shader*, aplicada ao segundo peão de xadrez e à esfera da curva de Bézier para comparação direta lado a lado).

7. **Mapeamento de texturas:** todos os objetos utilizam mapeamento de texturas a partir de 5 imagens carregadas combinadas com texturas procedurais em coordenadas de mundo (UV_WORLD, mantendo texels quadrados sem esticamento em paredes e pisos de qualquer dimensão), coordenadas UV de atlas (UV_OBJ), projeção esférica (UV_SPHERE) e projeção tri-planar no espaço do modelo (UV_PLANAR_XY).

8. **Curva de Bézier cúbica:** esfera decorativa flutuante percorrendo continuamente (ida e volta) uma trajetória tridimensional em "S" definida por polinômios de Bernstein de grau 3 na parte superior da sala.

9. **Animações baseadas no tempo — Δt:** toda movimentação da aplicação (caminhada, gravidade do jogador, queda dos objetos soltos, rotação do objeto na mão, órbita da câmera *look-at*, curva de Bézier, animação do botão e deslocamento da porta) é integrada em função de g_DeltaTime.