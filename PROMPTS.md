# Prompts de IA

Registro dos prompts usados para gerar código neste trabalho, conforme exigido
pelo enunciado da disciplina.

## Convenção adotada

- Todo commit cujo código foi gerado ou editado por IA tem a mensagem iniciada
  por `IA:`.
- O prompt correspondente é registrado neste arquivo, em uma seção nova, e
  commitado junto com o código que ele gerou.
- Código escrito por nós não aparece aqui e seus commits não levam o prefixo.
- `SPEC.md` e `README.md` não foram escritos com IA.

---

## Registro

<!--
Formato de cada entrada:

### <data> — <arquivo(s) afetado(s)>

**Commit:** `<hash curto>`

**Prompt:**

```
<prompt literal enviado à ferramenta>
```

**Ferramenta:** <nome>

**O que foi aproveitado:** <ajustes manuais feitos em cima da saída>
-->

### 2026-10-24 — M0: modularização, cena por instâncias, sala e delta time

**Commit:** `6ee5980`

**Arquivos gerados/alterados por IA:** `src/scene.h`, `src/scene.cpp`,
`src/collisions.h`, `src/collisions.cpp`, `data/cube.obj`,
`src/shader_fragment.glsl`, `src/main.cpp`, `include/matrices.h`,
`CMakeLists.txt`

**Prompt:**

```
Marco M0 do plano de implementação: a partir do template do laboratório,
criar um módulo de cena com uma struct Instance (malha + posição + rotação +
escala + material) e uma lista global desenhada por um laço, no lugar das
chamadas fixas de DrawVirtualObject; montar a sala com paredes, piso e teto
como caixas escaladas a partir de um cubo unitário, com um vão de saída
elevado na parede +X; reescrever o fragment shader trocando o if/else de
object_id por material por instância, com UV derivada da posição em mundo
para que a textura não estique em paredes de tamanhos diferentes; criar
collisions.cpp com AABB, AABB x AABB e raio x AABB; e introduzir delta time
no laço principal.
```

**Ferramenta:** Claude (Anthropic)

**O que foi aproveitado:** <preencher após revisão — o que foi mantido, o que
foi corrigido à mão e por quê>

### 2026-10-28 — M1: câmera 1ª pessoa, movimentação, gravidade e colisão por eixo

**Commit:** `e25e579`

**Arquivos gerados/alterados por IA:** `src/camera.h`, `src/camera.cpp`,
`src/player.h`, `src/player.cpp`, `src/collisions.h`, `src/collisions.cpp`,
`src/main.cpp`, `CMakeLists.txt`

**Prompt:**

```
Implemente a M1-andar do plano da entrega parcial, contido no plano.md
```

**Ferramenta:** Gemini (Google Antigravity)

**O que foi aproveitado:** <preencher após revisão — o que foi mantido, o que
foi corrigido à mão e por quê>

### 2026-10-30 — M2: picking, carregar objeto e perspectiva forçada

**Commit:** `db1af73`

**Arquivos gerados/alterados por IA:** `src/grab.h`, `src/grab.cpp`,
`src/main.cpp`, `CMakeLists.txt`

**Prompt:**

```
Marco M2 do plano de implementação, sobre o M1 já existente: criar um módulo
grab com a mecânica de perspectiva forçada do Superliminal. Construir o raio
do cursor a partir da base ortonormal da câmera (sem gluUnProject nem
glm::unProject, que são proibidas); fazer picking por raio x AABB escolhendo
o objeto marcado como grabbable; enquanto carregado, manter o objeto no mesmo
ponto da tela com tamanho aparente constante, aplicando escala proporcional à
distância; ao posicionar, não usar o ponto atingido pelo raio diretamente, e
sim resolver a forma fechada d = t_hit / (1 + r0/d0) e depois refinar por
busca binária testando a AABB do objeto contra a cena; travar o FOV enquanto
carrega; permitir rotação do objeto na mão com Q e E e ajuste de alcance pela
roda do mouse.
```

**Ferramenta:** Claude (Anthropic)

**Validação:** a matemática foi conferida por um teste numérico fora do
repositório, verificando escala proporcional à distância, invariância do raio
angular, contato com a parede sem penetração e recuo diante de obstáculo
lateral.

**O que foi aproveitado:** <preencher após revisão>

### 2026-10-30 — M3: curva de Bézier cúbica, câmera look-at e fechamento da parcial

**Commit:** `4ebec8f`

**Arquivos gerados/alterados por IA:** `src/bezier.h`, `src/bezier.cpp`,
`src/camera.h`, `src/camera.cpp`, `src/grab.h`, `src/grab.cpp`,
`src/scene.h`, `src/scene.cpp`, `src/main.cpp`, `CMakeLists.txt`

**Prompt:**

```
leia todos os arquivos para pegar o contexto do trabalho, e depois excute o passo M3-Fechar a parcial do plano
```

**Ferramenta:** Gemini (Google Antigravity)

**O que foi aproveitado:** <preencher após revisão — o que foi mantido, o que
foi corrigido à mão e por quê>

### 2026-10-31 — M4: shadow mapping (funcionalidade extra)

**Commit:** `333bfa0`

**Arquivos gerados/alterados por IA:** `src/shadow.h`, `src/shadow.cpp`,
`src/shader_shadow_vertex.glsl`, `src/shader_shadow_fragment.glsl`,
`src/shader_fragment.glsl`, `src/main.cpp`, `CMakeLists.txt`

**Prompt:**

```
Marco M4 do plano de implementação: implementar shadow mapping como a
funcionalidade extra obrigatória, que o professor pediu explicitamente.
Criar um módulo shadow com framebuffer e textura de profundidade, com as
matrizes View e Projection da luz construídas por Matrix_Camera_View e
Matrix_Perspective de matrices.h (sem funções prontas). Tratar a luz como um
holofote no teto apontando para baixo, usando a mesma posição já usada no
cálculo de iluminação para que sombra e sombreamento fiquem coerentes.
Adicionar um par de shaders que só grava profundidade do ponto de vista da
luz, e no fragment shader principal projetar o fragmento no espaço da luz,
comparar profundidades com bias dependente da inclinação contra shadow acne e
suavizar a borda com PCF 3x3. Renderizar o passo de profundidade depois de
toda a lógica do quadro e antes do passo de cor, e permitir ligar e desligar
a sombra por tecla.
```

**Ferramenta:** Claude (Anthropic)

**Validação:** os dois programas de GPU foram compilados e linkados fora do
jogo, via WebGL2 (GLSL ES 3.00, mais estrito que o 3.30 desktop), e a lista de
uniforms ativos foi cruzada com os nomes buscados em main.cpp.

**O que foi aproveitado:** <preencher após revisão>

### 2026-10-31 — Correção do M4 e revisão visual da fase

**Commit:** `333bfa0`

**Arquivos gerados/alterados por IA:** `src/shadow.h`, `src/shadow.cpp`,
`src/shader_fragment.glsl`, `src/scene.h`, `src/scene.cpp`, `src/bezier.cpp`,
`src/main.cpp`

**Prompt:**

```
A sombra está cortando nas paredes e a iluminação não deixa claro de onde a
luz vem. Corrigir e revisar o visual da fase: trocar o mapa de sombra de
projeção perspectiva (cone a partir de uma luz dentro da sala, que nunca
alcança o topo das paredes) para projeção ortográfica de uma luz direcional,
com o volume ajustado à caixa que envolve a fase; usar ambiente hemisférico
para as paredes não ficarem chapadas; criar uma luminária visível embutida no
teto com material emissivo, que não projeta sombra; substituir as texturas de
tijolo e terreno do cenário por texturas procedurais na paleta da imagem de
referência do SPEC (paredes creme em painéis com juntas e rodapé verde, piso
verde com grade, teto claro em painéis); e ampliar a sala para 12 x 9 x 4,2 m
reduzindo o tamanho dos objetos, reposicionando a curva de Bézier e o jogador.
```

**Ferramenta:** Claude (Anthropic)

**Validação:** os dois programas de GPU foram recompilados via WebGL2 e os
uniforms cruzados com main.cpp. Um teste numérico fora do repositório
confirmou que os 8 cantos da caixa da fase, o topo das quatro paredes e um
objeto ampliado junto ao canto caem todos dentro do cubo NDC da luz — ou seja,
não existe mais ponto fora do volume onde a sombra pudesse cortar.

**Correção durante a revisão:** com a luz passando a ser direcional e vinda
de cima, o teto da sala passou a bloquear a luz no passo de profundidade e
toda a cena era declarada em sombra. Foi acrescentado o campo `casts_shadow`
em `Instance`: a casca da sala e as luminárias recebem sombra mas não a
projetam, e apenas os objetos da fase entram no passo de profundidade. A
filtragem do mapa também passou de GL_LINEAR para GL_NEAREST, já que
interpolar profundidades antes da comparação erra nas silhuetas.

**Segunda correção:** as faces viradas para a luz apareciam escurecidas por
shadow acne, porque faces quase de perfil ocupam poucos texels no mapa e a
profundidade varia demais dentro de cada um. Foi adicionado *normal offset
bias*: o ponto é deslocado ao longo da normal antes de ser projetado no espaço
da luz, com deslocamento crescente conforme a luz fica rasante. As duas faixas
de luminária foram unificadas em uma só, porque duas fontes visíveis
contradiziam a direção única das sombras e o SPEC define uma luz principal.

**Terceira correção (bug de estado de OpenGL):** o coelho e a esfera
renderizavam pretos. Causa: `ShadowMapInit` criava a textura de profundidade
sem chamar `glActiveTexture` antes, agindo sobre a unidade de textura que
`LoadTextureImage` havia deixado ativa (a 1, do rocky_terrain); o
`glBindTexture(..., 0)` do final desligava aquela unidade, e todo objeto que
usava a imagem 1 passava a ler preto. Corrigido selecionando a unidade do mapa
de sombra antes de criar a textura e restaurando a unidade 0 depois.

**Quarta correção (modelo de luz):** uma luz direcional tem a mesma direção
em todo ponto da sala, então objetos situados exatamente sob a luminária
recebiam luz inclinada, o que é fisicamente impossível. A iluminação passou a
usar uma LUZ EM LINHA: o shader procura, para cada fragmento, o ponto mais
próximo do segmento que representa a faixa de luz, de modo que a direção varie
com a posição — vertical sob a faixa, inclinada ao lado dela. Foi acrescentada
atenuação linear fraca com a distância até o segmento. O mapa de sombra
continua ortográfico, com direção própria quase vertical, porque uma projeção
ortográfica exige uma direção única.

**Ajuste de cena pedido:** a faixa central foi reduzida a 10% do tamanho e
foi acrescentada uma segunda luminária, um pendente em cone na quina oposta à
porta. O cone é uma malha nova (`data/cone.obj`) gerada por revolução com 32
segmentos. Como a faixa curta passou a se comportar como fonte pontual, a sua
atenuação ganhou termo quadrático, e as intensidades foram recalibradas
medindo o render para não saturar. A segunda luz ilumina mas não projeta
sombra: isso exigiria um segundo mapa de profundidade e um passo de
renderização a mais por quadro.

**Quinta correção (sombra onidirecional):** a sombra não acompanhava a luz.
A iluminação usava a posição da luminária, mas o mapa de sombra usava uma
direção fixa quase vertical, então a sombra caía sempre reto para baixo
independentemente de onde o objeto estivesse em relação à lâmpada. Foi
substituído por SHADOW CUBE MAP, um por luminária: seis renderizações de 90
graus gravando a distância euclidiana até a primeira superfície em cada
direção. A consulta no shader é feita por direção, então a sombra sai
radialmente da fonte. As duas luzes passaram a ser pontuais, com a mesma
posição usada no sombreamento e no mapa. Um cone único apontado para baixo não
serviria: um objeto erguido perto do teto e longe do eixo fica a quase 90
graus da lâmpada e cairia fora de qualquer cone possível.

**Spotlight (a partir do material da disciplina):** a Aula 17-18, páginas 79
a 88, define fonte pontual, spotlight e direcional, e dá o teste do cone — um
ponto não é iluminado quando dot((p−l)/|p−l|, v) < cos(alpha). O pendente, que
é uma cúpula em cone, passou de fonte pontual a spotlight apontando para
baixo, com abertura de 45 graus e borda suavizada por smoothstep em vez do
corte seco.

**Rebalanceamento do ambiente:** com uma caixa grande tapando a luminária
central, a sala quase não escurecia. A sombra estava correta; o que sustentava
a cena era o termo ambiente, que representa luz já refletida e por isso não é
cortado por sombra. Medindo quatro níveis no render, 0.30/0.17 com luzes em
1.70 ficou como melhor ponto: bloquear a luz central passou a escurecer a sala
em 29%, contra 22% antes, sem saturar a imagem. Também foram colocados tetos
no normal offset, no bias e no raio do PCF, para que superfícies muito
rasantes não descolem a sombra do objeto e para que sombras distantes não
virem borrão.

**Dois defeitos no passo de profundidade:** (1) o passo herdava o backface
culling do desenho normal, então um objeto que ENVOLVE a luz não projetava
sombra alguma — de dentro dele só se enxergam as faces de trás, que eram
descartadas. Medido: caixa envolvendo a luminária escurecia a sala só 1,8%;
com o culling desligado no passo de profundidade, 35,4%. (2) O near plane do
cube map era 0,05 m, e qualquer parte de um objeto encostado na luminária era
recortada e deixava de projetar; reduzido para 0,02 m, o que custa pouca
precisão porque o mapa guarda distância em textura float e o z-buffer só
ordena os objetos entre si.

**O que foi aproveitado:** <preencher após revisão>


### 2026-11-08 — M5: assets (peão por revolução, dado, cubo mágico, texturas), instâncias e Gouraud vs Blinn-Phong

**Commit:** `f9e7076`

**Arquivos gerados/alterados por IA:** `data/pawn.obj`, `data/die.obj`,
`data/rubik.obj`, `data/die_diff.jpg`, `data/rubik_diff.jpg`,
`data/pawn_wood_diff.jpg`, `data/FONTES.txt`, `src/scene.h`, `src/scene.cpp`,
`src/shader_vertex.glsl`, `src/shader_fragment.glsl`, `src/main.cpp`

**Prompt:**

```
execute the plan phase M5
```

**Ferramenta:** Gemini (Google Antigravity)

**O que foi aproveitado:** <preencher após revisão — o que foi mantido, o que
foi corrigido à mão e por quê>


### 2026-11-09 — M6: a fase (botão, porta, saída) e gravidade nos objetos soltos

**Commit:** `f8ef9b8`

**Arquivos gerados/alterados por IA:** `src/physics.h`, `src/physics.cpp`
(novos), `src/level.h`, `src/level.cpp` (novos), `src/collisions.h`,
`src/collisions.cpp`, `src/scene.h`, `src/scene.cpp`, `src/grab.h`,
`src/grab.cpp`, `src/player.h`, `src/main.cpp`, `src/shader_fragment.glsl`,
`CMakeLists.txt`

**Prompt:**

```
fiz o pull do m5
analisa e vamos para o m6 - adiciona no m6 a gravidade. Quando soltar o click, o objeto cai
```

**Ferramenta:** Claude (Anthropic)

**Resumo do que foi gerado:**

- Gravidade nos objetos pegáveis (`physics.cpp`): Euler semi-implícito, igual
  ao jogador. O apoio é procurado por `FindSupportHeight` em `collisions.cpp`
  (piso, topo de outro objeto, plataforma, cabeça do jogador), com tolerância
  de 2 cm para que um objeto pousado com folga de milímetros não atravesse o
  piso.
- Controle de segurar para carregar (`GrabConfig::HOLD_TO_CARRY`): apertar o
  botão esquerdo pega, soltar larga e o objeto cai. Se não couber onde está,
  a largada fica pendente e é tentada a cada quadro.
- Botão no piso (não sólido, afunda quando algo está em cima), com três
  estados: vermelho, âmbar (algo leve demais) e verde (objeto com altura
  >= 1 m). A porta desce para dentro da parede enquanto o botão está ativo e
  só volta a subir se não for prender o jogador ou um objeto.
- Corredor do lado de fora da saída, com painel luminoso no fundo; chegar
  nele conclui a fase. Tecla N reinicia.
- `JUMP_SPEED` de 4.2 para 4.8 m/s (pulo de ~0,73 m para ~0,96 m), para a
  saída a 2,2 m ser alcançável com dois objetos empilhados.
- Texturas procedurais da porta e do botão em coordenadas do modelo, porque
  a porta se move.

**Validação:** teste sem janela (lógica pura, com as mesmas funções do jogo):
dado solto a 2 m pousa em 0,550 s (teórico 0,552 s) exatamente no piso; dado
pequeno no botão só deixa âmbar; dado de 1,5 m abre a porta; jogador sobe
degrau → bloco → saída e vence; objeto que cai para fora volta ao lugar.
Shaders compilados e linkados em WebGL2.

**O que foi aproveitado:** <preencher após revisão>


### 2026-11-15 — M7: acabamento, caça a bugs (colisão, textura, flickering) e metadados

**Commit:** `<preencher com o hash>`

**Arquivos gerados/alterados por IA:** `src/scene.h`, `src/grab.cpp`,
`src/physics.cpp`, `src/level.cpp`, `src/main.cpp`,
`src/shader_fragment.glsl`, `Makefile.macOS`, `README.md`,
`metadados-entrega.json`, `PROMPTS.md`

**Prompt:**

```
execute the m7
```

**Ferramenta:** Gemini (Google Antigravity)

**Resumo do que foi gerado:**

- Correção do curso da porta da saída (`Puzzle::DOOR_TRAVEL` de `1.99f` para
  `2.01f` em `src/scene.h`), fazendo com que o topo da porta aberta pare a
  $2{,}19\text{ m}$ ($1\text{ cm}$ abaixo do peitoril de $2{,}20\text{ m}$, em
  vez de $1\text{ cm}$ acima), eliminando o degrau de $1\text{ cm}$ que travava
  a passagem do jogador para o corredor externo e evitando faces coplanares.
- Ajuste da AABB de colisão da porta (`src/main.cpp`, `src/level.cpp`,
  `src/physics.cpp`) para cobrir toda a espessura da parede ($[6{,}00, 6{,}20]$)
  enquanto a malha visual permanece recuada ($0{,}10\text{ m}$), impedindo que o
  jogador se apoiasse na aba de $5\text{ cm}$ com a porta fechada sem causar
  *z-fighting*.
- Refinamento analítico do raio efetivo `r_eff` em `GrabUpdate` (`src/grab.cpp`)
  considerando a rotação atual `yaw` do objeto e o plano da face atingida
  (`hit.normal`), eliminando saltos/flickering da busca binária ao deslizar o
  objeto pelo piso ou paredes em ângulos oblíquos; atualização de `GrabUpdate`
  antes de `GrabTryRelease` no quadro e manutenção do objeto suspenso ao
  alternar para a câmera *look-at*.
- Ordenação de baixo para cima (`min.y` crescente) dos objetos em queda em
  `UpdateFallingObjects` (`src/physics.cpp`) para que pilhas de objetos caiam
  juntas no mesmo quadro.
- Mapeamento tri-planar suave no espaço do modelo para `UV_PLANAR_XY` no coelho
  (`src/shader_fragment.glsl`) eliminando textura esticada nas laterais,
  suavização com `smoothstep` das faixas diagonais da porta contra *flickering*,
  rodapé acompanhando o piso elevado do corredor externo e friso colorido na
  borda do botão.
- Preenchimento do `README.md`, `metadados-entrega.json` e atualização de
  `Makefile.macOS`.

**O que foi aproveitado:** <preencher após revisão — o que foi mantido, o que
foi corrigido à mão e por quê>


### 2026-11-15 — Revisão pós-M7: equilíbrio dos objetos, pilha, limpeza e textura nos emissivos

**Commit:** `<preencher com o hash>`

**Arquivos gerados/alterados por IA:** `src/collisions.h`, `src/collisions.cpp`,
`src/physics.h`, `src/physics.cpp`, `src/level.cpp`, `src/scene.h`,
`src/scene.cpp`, `src/grab.h`, `src/grab.cpp`, `src/main.cpp`,
`src/shader_fragment.glsl`

**Prompt:**

```
m7 feito pelo dani
faz um double check em todo o projeto.
aponta melhorias e possívels correções. Cita aqui tudo depois da análise. Não cria nada, por hora, nem modifica nada
[...]
4) textura nos emissivos e um quarto teste de intersecção, se sobrar tempo; (5) os ajustes de código do M7 (override da porta em função única, velocidade herdada na pilha, comentários velhos).

revisa, altera, testa. Segue também uma correção na imagem em anexo, onde o cubo deveria cair.
```

**Ferramenta:** Claude (Anthropic)

**Resumo do que foi gerado:**

- Equilíbrio (`physics.cpp`, `SupportFootprint` em `collisions.cpp`): um
  objeto apoiado só fica parado se a projeção do centro da sua AABB cair
  dentro da área de apoio (união das regiões de contato com as caixas na
  altura de apoio). Se não cai, ele acelera horizontalmente para o lado em
  que está pendurado (4 m/s², até 1,6 m/s), com o deslocamento resolvido por
  `ResolveAABBMovement`, até perder o contato e cair. Objeto apoiado sobre
  dois outros com o centro no vão entre eles continua em pé. Tombamento com
  rotação não foi implementado: toda a cena assume rotação só em Y.
- Pilha: `FindSupportHeight` passou a devolver o índice do apoio; o objeto de
  cima herda a velocidade vertical de um apoio que está caindo, em vez de
  zerar e ficar um passo atrás (folga de 4,5 cm durante a queda caiu a zero).
- `InstanceCollisionBox` em `scene.cpp` é o único lugar que sabe que a porta
  colide com a espessura inteira da parede; `main.cpp`, `physics.cpp` e
  `level.cpp` passaram a usá-la (antes o ajuste estava copiado nos três).
- `Instance::vel_y` virou `glm::vec3 vel`; campo morto `GrabState::r0`
  removido; comentários antigos de "luz única"/"luz em segmento" em
  `main.cpp` e `scene.h` reescritos.
- Quarto teste de intersecção: `RaySphere` (quadrática analítica) em
  `collisions.cpp`. Clicar na esfera da curva de Bézier, que não é sólida e
  não entra na lista de AABBs, leva a câmera look-at até ela, com uma parede
  na frente tendo prioridade.
- Emissivos (luminárias e painel da saída) recebem textura procedural de
  difusor: grade de 5 cm em coordenadas de mundo, linhas a 40% da intensidade
  para aparecerem apesar da saturação.

**Validação:** compilação de todos os `.cpp`; shaders compilados e linkados
em WebGL2; teste de lógica sem janela: cubo com centro 3,6 cm fora da borda
de um dado de 1,5 m desliza e chega ao chão em 0,98 s; com o centro 3,6 cm
para dentro, fica; peão apoiado como ponte sobre dois cubos fica; pilha solta
no ar desce unida; objeto deslizando para na parede (z = -4,500); puzzle
completo continua resolvível; raio×esfera confere com o valor analítico.

**O que foi aproveitado:** <preencher após revisão>


### 2026-11-20 — M8: tombar sobre a aresta, rolar (bola e peão), passo fixo da física e colisão por varredura

**Commit:** `bfe6e78`

**Arquivos gerados/alterados por IA:** `src/rigid.h`, `src/rigid.cpp`,
`src/tip.h`, `src/tip.cpp`, `src/roll.h`, `src/roll.cpp`, `src/physics.h`,
`src/physics.cpp`, `src/scene.h`, `src/scene.cpp`, `src/grab.h`,
`src/grab.cpp`, `src/level.cpp`, `src/collisions.h`, `src/collisions.cpp`,
`src/main.cpp`, `src/shader_fragment.glsl`, `CMakeLists.txt`,
`Makefile.macOS`, `test/*`, `tools/check.sh`, `PROMPTS.md`

**Prompt:**

```
Qual o plano para implementar uma mecânica de roll ao invés de deslizar?
E para aprimorar a colisão
```

```
antes de continuar, para cada tarefa, cria um agente para implementar em paralelo
```


**Ferramenta:** Claude (Anthropic), com cinco agentes em paralelo, cada um em
uma cópia própria do projeto e com arquivos exclusivos, coordenados por um
quadro compartilhado de mensagens.

**Resumo do que foi gerado:**

- Orientação completa dos objetos pegáveis (`rigid.cpp`): a Model matrix
  passou a ser `T * Ry(yaw) * tilt * S`. Rotação em torno de eixo qualquer
  (Rodrigues) escrita à mão, ortonormalização (Gram-Schmidt), rotação em
  torno do centro e em torno de uma reta (a aresta de apoio), poses estáveis
  por forma (caixa: uma das 24 orientações do cubo; peão: em pé ou deitado;
  bola: qualquer) e caixa de colisão por forma (AABB pelos 8 cantos para
  caixas, centro ± raio para a bola, cilindro exato para o peão).
- Tombar (`tip.cpp`): quando o centro de massa passa da borda do apoio, o
  objeto gira em torno da aresta como corpo rígido
  (`I_pivô · α = m g · braço`, com Steiner para a inércia), solta da aresta
  quando a face de baixo se separa (`ω² h ≥ g cos θ`, 51 a 57 graus), gira no
  ar com a velocidade angular que tinha e assenta numa face estável. Se o
  giro bateria numa parede, outro objeto ou o jogador, o objeto fica escorado
  até o obstáculo sair.
- Rolar (`roll.cpp`): só a bola e o peão deitado rolam, sem deslizar
  (ângulo = distância / raio). O peão deitado descreve um arco de cone,
  porque a base é mais larga que a cabeça (raio do arco de ~0,64 m, derivado
  por semelhança de triângulos a partir de `pawn.obj`). Atrito de rolamento,
  quique na parede com perda e conservação do momento angular no pouso.
- `physics.cpp` reescrito como máquina de estados por objeto (REST, FALL,
  TIP, SETTLE, ROLL) com sono, despenetração lateral e movimento vertical
  para cima também varrido. As constantes `ENABLE_TIPPING` e
  `ENABLE_ROLLING` em `physics.h` desligam as duas mecânicas e voltam ao
  deslizamento do M7.
- Passo fixo da física de 1/240 s com acumulador em `main.cpp`, para o
  resultado não depender do FPS; a colisão por eixo varre todo o intervalo
  percorrido (nada atravessa parede ou porta nem a 20 m/s) e passou a tratar
  caixa que já começa levemente interpenetrando.
- Bola pegável nova na cena; ao soltar, o objeto herda a velocidade da mão
  (média exponencial, limitada a 2 m/s); estado de movimento do objeto
  mostrado no HUD da câmera look-at.
- Testes sem janela em `test/` (`t_a1`, `t_a2`, `t_a3`, `t_b1`, `t_m8` e a
  regressão do M7 em `t_base`), rodados por `tools/check.sh`.

**Validação:** todos os testes passaram na integração final: `t_a1` 605 ok,
`t_a3` 164 ok, `t_a2` com 96 de 96 casos de tombo sem NaN e penetração máxima
de 0,1 mm, `t_b1` sem atravessar parede a 20 m/s, `t_m8` com 0 cenários
falhando com as mecânicas ligadas e desligadas (desligadas, os números são
os do M7). O caso do cubo de 0,36 m com o centro 3,6 cm fora da borda do dado
de 1,5 m tomba, solta aos ~52 graus e assenta numa face no chão em ~1,4 s; com
o centro 3,6 cm dentro, fica. Resultado idêntico a 30, 60 e 144 FPS. O
`main.cpp` só foi checado por compilação: não havia janela OpenGL no ambiente
da IA, então o comportamento visual não foi visto por ela.

**O que foi aproveitado:** <preencher após revisão>

### 2026-11-27 — M9: segunda fase, platô em balanço, dois botões e tempo total

**Commit:** `be85dfc`

**Arquivos gerados/alterados por IA:** `src/scene.h`, `src/scene.cpp`,
`src/level.h`, `src/level.cpp`, `src/main.cpp`, `src/bezier.cpp`,
`test/t_m9.cpp` (novo), `test/t_base.cpp`, `test/t_m8.cpp`, `test/t_a3.cpp`

**Prompt:**

```
altere o local do botão para longe da saída (insira na lateral esquerda da sala)
Crie uma segunda fase, com dois peões, 1 dado e o coelho flutuando no lugar da bola. Mesma dinâmica, mas a sala diferente, com dois botões e uma porta para sair. Um dos botões ficará abaixo de um platô com uma altura 1/3 da parede, sendo necessário encaixar um objeto abaixo dele e acima do botão. Lembre-se das luzes da sala. Mesma sala, com uma adição do platô (tipo uma mesa mas fixa apenas na parede, sem pés). Adiciona esse botão e o platô abaixo da janela de saída, e o outro botão no outro lado da sala. Finalizando isso, contamos o tempo total para finalizar.
```

**Ferramenta:** Claude (Anthropic).

**Resumo do que foi gerado:**

- Fases como conceito: `Phase::ONE` e `Phase::TWO` em `scene.h`, `BuildScene`
  passou a receber a fase, e `BuildPhaseOne` / `BuildPhaseTwo` montam os
  objetos de cada uma sobre a mesma casca de sala (`BuildShell`).
- Botão da fase 1 movido para a lateral `-X`, em (−3,2; −3,4), longe da saída.
- Fase 2: platô em balanço preso só na parede `+X` (sem pés), com a face de
  cima a 1,40 m — um terço dos 4,2 m da parede — 12 cm de espessura e 1,20 m
  de avanço, logo abaixo do vão da saída. Textura de tijolo com `UV_WORLD`,
  para o texel ficar do mesmo tamanho do da parede e a prateleira ler como
  alvenaria.
- Dois botões (`g_Buttons`, um vetor de `ButtonSpec`): o A embaixo do platô,
  o B no lado oposto da sala. A porta só abre com os dois verdes ao mesmo
  tempo. O botão A exige um objeto de pelo menos 1,00 m que ainda caiba nos
  1,28 m livres embaixo do platô: é uma janela de 28 cm, e é ela que faz o
  puzzle da fase.
- Objetos da fase 2: dois peões (um Blinn-Phong por fragmento, outro Gouraud
  por vértice), um dado e o coelho no lugar da esfera na curva de Bézier, com
  pontos de controle novos que não cruzam o platô nem o vão da saída.
- Luzes repensadas para a sala nova: a luminária do teto deslocada para
  x = 2,5, de modo que a atenuação ainda chegue em 0,47 sobre o botão A, e o
  pendente em cone colocado sobre o botão B. Os cube maps de sombra são
  refeitos na troca de fase.
- Troca automática de fase 2,5 s depois de vencer a fase 1, levando o tempo
  acumulado; cronômetro por fase e total no HUD, e tela de fim de jogo.
- Correção pedida no segundo prompt: o platô passou a projetar sombra
  (`casts_shadow = true`). Ele havia sido deixado sem sombra por receio de
  escurecer o botão embaixo; o botão continua legível porque o termo ambiente
  hemisférico não é cortado pela sombra.
- Teste novo `test/t_m9.cpp` com 15 verificações, dos limites da geometria ao
  encaixe do objeto embaixo do platô e à fase 2 jogada de ponta a ponta.

**Validação:** `t_m9` com 0 falhas, e `t_base`, `t_a1`, `t_a2`, `t_a3`, `t_b1`
e `t_m8` seguiram passando. Como nos marcos anteriores, não havia janela
OpenGL no ambiente da IA: o `main.cpp` só foi verificado por compilação e o
resultado visual foi conferido pela dupla rodando o jogo.

**O que foi aproveitado:** <preencher após revisão>

---

### 2026-12-06 — M10: boneco por fotogrametria na fase 2, metadados e marcação das FONTES

**Commit:** `<preencher com o hash>`

**Arquivos gerados/alterados por IA:** `data/mario.obj` (novo),
`data/mario_diff.jpg` (novo), `data/FONTES.txt`, `src/scene.cpp`,
`src/main.cpp`, `src/shader_fragment.glsl`, `src/shadow.h`, `test/stub.cpp`,
`test/t_m9.cpp`, `metadados-entrega.json`, `PROMPTS.md`, e o cabeçalho com a
palavra FONTE em `include/matrices.h`, `include/utils.h`,
`include/dejavufont.h`, `include/stb_image.h`, `include/tiny_obj_loader.h`,
`src/glad.c`, `src/textrendering.cpp`, `src/correcao.cpp`,
`src/stb_image.cpp` e `src/tiny_obj_loader.cpp`

**Prompt:**

```
sobre o ponto de Fotogrametria, procura no meu pc em C:\Users\leo\Desktop\MeshroomCache se tem alguma coisa que dê pra usar. Podemos colocar o mario de canto em alguma das salas.
```

**Ferramenta:** Claude (Anthropic).

**Resumo do que foi gerado:**

- Recuperação do boneco a partir do cache do Meshroom. Dos três resultados
  texturizados guardados, só um tinha o boneco; os outros dois eram
  reconstruções escuras sem forma. O escolhido tinha 958 mil faces e continha
  a mesa inteira junto com o boneco.
- Extração, feita em Python (numpy/PIL) fora do jogo: as faces foram
  classificadas amostrando o atlas no centroide UV de cada uma, o aglomerado
  do boneco foi isolado por voxels vizinhos, o plano da mesa foi ajustado por
  SVD (o referencial do scan estava inclinado) e a malha girada para esse
  plano virar o chão. Depois: recorte em cilindro, limpeza das faces soltas
  pela silhueta em faixas de altura, simplificação por agrupamento de
  vértices de 84 mil para 17,6 mil faces, e normalização para a convenção das
  outras malhas do projeto (centrada na origem, altura 1).
- Textura: os dois atlas de 4096×4096 da reconstrução viraram um só de
  2048×1024, com os UVs remapeados (a AliceVision escreve o segundo atlas com
  u em [1, 2)), porque o shader usa uma textura por instância.
- `TextureImage5` acrescentada ao `shader_fragment.glsl` e ao `main.cpp`. Os
  cube maps de sombra subiram das unidades de textura 5 e 6 para 6 e 7, que
  passaram a colidir com a textura nova.
- O boneco entrou na fase 2 como objeto de verdade — sólido, pegável,
  escalável pela mecânica e projetando sombra — no canto `+X`/`−Z`, longe do
  platô, do botão A e do dado. Forma física `SHAPE_BOX`: tomba e fica
  deitado, mas não rola, que é o comportamento de um boneco e não de um corpo
  de revolução.
- `metadados-entrega.json` reescrito com os nomes de chave exatos do
  enunciado (`titulo_trabalho`, `git_hash_commit_final`, `url_github`,
  `periodo_letivo`, `local_do_video` e `integrantes` com `nome`,
  `cartao_ufrgs`, `turma`, `nome_de_usuario_no_github` e `email`).
- Marcação das FONTES: cabeçalho com a palavra FONTE em maiúsculo nos
  arquivos vindos do código base da disciplina e das bibliotecas de
  terceiros, bloco consolidado no topo de `src/main.cpp` com biblioteca,
  endereço e licença de cada uma, e entrada do boneco no `data/FONTES.txt`.

**Validação:** `t_m9` ganhou duas verificações para o boneco (está entre os
pegáveis, fica no canto livre do platô, é sólido, projeta sombra, usa a
textura 5 e tem forma de caixa) e passou com 0 falhas, assim como `t_base`,
`t_a1`, `t_a2`, `t_a3`, `t_b1` e `t_m8`. O `main.cpp` e os shaders de novo só
foram verificados por compilação: sem janela OpenGL no ambiente da IA, a
aparência do boneco em cena, a sombra que ele projeta e a leitura da textura
na unidade nova precisam ser conferidas pela dupla rodando o jogo.

**O que foi aproveitado:** <preencher após revisão>
