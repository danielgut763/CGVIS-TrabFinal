#include "scene.h"
#include "matrices.h"
#include "collisions.h"
#include "rigid.h"

std::vector<Instance> g_Instances;

glm::vec3 g_LampP0(0.0f);
glm::vec3 g_LampP1(0.0f);
glm::vec3 g_Lamp2Pos(0.0f);
int       g_BezierInstance = -1;
int       g_DoorInstance   = -1;

glm::vec3 g_BezierP[4] = { glm::vec3(0.0f), glm::vec3(0.0f),
                           glm::vec3(0.0f), glm::vec3(0.0f) };

std::vector<ButtonSpec> g_Buttons;

Material MakeMaterial(int texture_id, int uv_mode, float uv_scale,
                      float ks, float shininess,
                      int pattern, float emissive,
                      int shading)
{
    Material m;
    m.texture_id = texture_id;
    m.uv_mode    = uv_mode;
    m.uv_scale   = uv_scale;
    m.ks         = ks;
    m.shininess  = shininess;
    m.pattern    = pattern;
    m.emissive   = emissive;
    m.shading    = shading;
    return m;
}

void SceneWorldBounds(glm::vec3* out_min, glm::vec3* out_max)
{
    const float HX = Room::HALF_X;
    const float HZ = Room::HALF_Z;
    const float H  = Room::HEIGHT;
    const float T  = Room::THICKNESS;

    // Margem generosa em +X porque o patamar externo da saida fica para fora
    // da parede; o resto segue a caixa da sala.
    if (out_min) *out_min = glm::vec3(-HX - T - 0.5f, -T - 0.5f, -HZ - T - 0.5f);
    if (out_max) *out_max = glm::vec3( HX + T + 2.5f,  H  + T + 0.5f,  HZ + T + 0.5f);
}

glm::mat4 InstanceModelMatrix(const Instance& inst)
{
    // T * Ry * tilt * S. A ordem importa: a escala e aplicada primeiro (mais a
    // direita), depois a inclinacao (M8), o yaw, e so entao a translacao.
    return Matrix_Translate(inst.pos.x, inst.pos.y, inst.pos.z)
         * Matrix_Rotate_Y(inst.yaw)
         * inst.tilt
         * Matrix_Scale(inst.scale.x, inst.scale.y, inst.scale.z);
}

AABB InstanceCollisionBox(int idx, const glm::vec3& local_min, const glm::vec3& local_max)
{
    return InstanceCollisionBox(g_Instances[idx], idx, local_min, local_max);
}

AABB InstanceCollisionBox(const Instance& inst, int idx,
                          const glm::vec3& local_min, const glm::vec3& local_max)
{
    // Objetos pegaveis (M8) podem estar inclinados (tilt). A caixa pelos 8
    // cantos rotacionados serve para os que tem forma de caixa, mas incha os
    // redondos: um peao deitado girando no proprio eixo cresceria ate 41% e
    // flutuaria acima do piso. BodyWorldAABB (rigid.cpp) escolhe a caixa
    // certa pela forma (BOX: 8 cantos; PAWN: cilindro exato; SPHERE: centro
    // +- raio). O cenario nunca gira, entao continua com AABBTransform.
    AABB box = inst.grabbable ? BodyWorldAABB(inst, local_min, local_max)
                              : AABBTransform(local_min, local_max, InstanceModelMatrix(inst));

    // A porta e desenhada com 0,10 m de espessura, no meio da parede, para
    // nao brigar no z-buffer com o pedaco de parede abaixo do vao. Na colisao
    // ela ocupa a espessura inteira, senao sobraria uma aba de 5 cm de cada
    // lado onde o jogador poderia se apoiar com a porta fechada.
    if (idx == g_DoorInstance)
    {
        box.min.x = Room::HALF_X;
        box.max.x = Room::HALF_X + Room::THICKNESS;
    }

    return box;
}

// Auxiliar para nao repetir a construcao de cada caixa.
static Instance Box(const glm::vec3& center, const glm::vec3& size,
                    const Material& mat, bool solid)
{
    Instance i;
    i.mesh         = "the_cube";
    i.pos          = center;
    i.yaw          = 0.0f;
    i.scale        = size;     // o cubo tem lado 1, entao escala == tamanho em metros
    i.mat          = mat;
    i.solid        = solid;
    i.grabbable    = false;
    i.casts_shadow = false;    // casca da sala e luminarias: ver scene.h
    return i;
}

// Placa de um botao no piso, mais a entrada correspondente em g_Buttons.
// "clearance" e a altura livre acima dela (0 = ceu aberto; na fase 2, a face
// de baixo do plato).
static void AddButton(std::vector<Instance>& out, const glm::vec3& center,
                      float min_height, float clearance)
{
    ButtonSpec spec;
    spec.center     = glm::vec3(center.x, 0.0f, center.z);
    spec.size       = Puzzle::BUTTON_SIZE;
    spec.min_height = min_height;
    spec.clearance  = clearance;

    // Placa fina, NAO solida: quem decide se ha algo em cima e level.cpp, por
    // sobreposicao de AABBs. Solida, ela viraria um degrau de 5 cm que travaria
    // o jogador ao caminhar.
    Instance plate = Box(glm::vec3(center.x, Puzzle::BUTTON_UP_H*0.5f, center.z),
                         glm::vec3(spec.size, Puzzle::BUTTON_UP_H, spec.size),
                         MakeMaterial(0, UV_OBJ, 1.0f, 0.25f, 36.0f, PATTERN_BUTTON_IDLE),
                         false);

    spec.instance = (int)out.size();
    out.push_back(plate);
    g_Buttons.push_back(spec);
}

// Casca da sala, igual nas duas fases: piso, teto, as quatro paredes (a de +X
// dividida para abrir o vao da saida), a porta e o corredor externo.
static void BuildShell(std::vector<Instance>& out)
{
    const float HX = Room::HALF_X;
    const float HZ = Room::HALF_Z;
    const float H  = Room::HEIGHT;
    const float T  = Room::THICKNESS;

    // Largura externa, usada em piso e teto para fechar os cantos.
    const float OUT_X = 2.0f*HX + 2.0f*T;
    const float OUT_Z = 2.0f*HZ + 2.0f*T;

    // -----------------------------------------------------------------------
    // Materiais do cenario.
    //
    // Parede, piso e teto nao usam imagem: a cor vem de uma textura
    // PROCEDURAL avaliada no fragment shader, como o SPEC.md especifica. A
    // coordenada continua sendo UV_WORLD (em metros), entao os paineis e a
    // grade tem o mesmo tamanho em qualquer parede, independente da escala da
    // caixa que a desenha.
    // -----------------------------------------------------------------------
    Material wall_mat    = MakeMaterial(0, UV_WORLD, 1.0f, 0.04f, 20.0f, PATTERN_WALL);
    Material floor_mat   = MakeMaterial(0, UV_WORLD, 1.0f, 0.06f, 28.0f, PATTERN_FLOOR);
    Material ceiling_mat = MakeMaterial(0, UV_WORLD, 1.0f, 0.02f, 12.0f, PATTERN_CEILING);

    // --- piso e teto ---
    out.push_back(Box(glm::vec3(0.0f, -T*0.5f,     0.0f), glm::vec3(OUT_X, T, OUT_Z), floor_mat,   true));
    out.push_back(Box(glm::vec3(0.0f,  H + T*0.5f, 0.0f), glm::vec3(OUT_X, T, OUT_Z), ceiling_mat, true));

    // --- paredes inteiras ---
    out.push_back(Box(glm::vec3(0.0f, H*0.5f, -HZ - T*0.5f), glm::vec3(OUT_X, H, T), wall_mat, true)); // fundo (-Z)
    out.push_back(Box(glm::vec3(0.0f, H*0.5f,  HZ + T*0.5f), glm::vec3(OUT_X, H, T), wall_mat, true)); // frente (+Z)
    out.push_back(Box(glm::vec3(-HX - T*0.5f, H*0.5f, 0.0f), glm::vec3(T, H, 2.0f*HZ), wall_mat, true)); // esquerda (-X)

    // --- parede da direita (+X), dividida em tres para abrir a saida ---
    {
        const float hw      = Room::EXIT_WIDTH * 0.5f;
        const float side_w  = HZ - hw;
        const float side_cz = hw + side_w*0.5f;

        out.push_back(Box(glm::vec3(HX + T*0.5f, Room::EXIT_Y0*0.5f, 0.0f),
                          glm::vec3(T, Room::EXIT_Y0, Room::EXIT_WIDTH), wall_mat, true));
        out.push_back(Box(glm::vec3(HX + T + 0.6f, Room::EXIT_Y0 - T*0.5f, 0.0f),
                          glm::vec3(1.2f, T, Room::EXIT_WIDTH + 0.4f), floor_mat, true));
        // -------------------------------------------------------------------
        // Porta da saida (M6). Preenche o vao inteiro, do peitoril (EXIT_Y0)
        // ao teto, no meio da espessura da parede. Ao abrir, desce para
        // dentro do pedaco de parede abaixo do vao (ver level.cpp).
        // -------------------------------------------------------------------
        {
            const float door_h = H - Room::EXIT_Y0;
            Instance door = Box(glm::vec3(HX + T*0.5f, Room::EXIT_Y0 + door_h*0.5f, 0.0f),
                                glm::vec3(Puzzle::DOOR_THICKNESS, door_h, Room::EXIT_WIDTH),
                                MakeMaterial(0, UV_OBJ, 1.0f, 0.30f, 40.0f, PATTERN_DOOR),
                                true);
            g_DoorInstance = (int)out.size();
            out.push_back(door);
        }

        // -------------------------------------------------------------------
        // Corredor do lado de fora, sobre a plataforma: duas paredes laterais,
        // teto e, no fundo, um painel luminoso que marca a saida. Chegar nele
        // conclui a fase.
        // -------------------------------------------------------------------
        {
            const float L     = Puzzle::CORRIDOR_LENGTH;
            const float y0    = Room::EXIT_Y0;
            const float ch    = H - y0;               // altura interna
            const float x_mid = HX + T + L*0.5f;

            out.push_back(Box(glm::vec3(x_mid, y0 + ch*0.5f, -(hw + T*0.5f)),
                              glm::vec3(L, ch, T), wall_mat, true));
            out.push_back(Box(glm::vec3(x_mid, y0 + ch*0.5f,  (hw + T*0.5f)),
                              glm::vec3(L, ch, T), wall_mat, true));
            out.push_back(Box(glm::vec3(x_mid + T*0.5f, H + T*0.5f, 0.0f),
                              glm::vec3(L + T, T, Room::EXIT_WIDTH + 2.0f*T), ceiling_mat, true));

            Material exit_mat = MakeMaterial(0, UV_OBJ, 1.0f, 0.0f, 1.0f,
                                             PATTERN_TEXTURE, 1.6f);
            out.push_back(Box(glm::vec3(HX + T + L + 0.05f, y0 + ch*0.5f, 0.0f),
                              glm::vec3(0.10f, ch, Room::EXIT_WIDTH), exit_mat, true));
        }

        out.push_back(Box(glm::vec3(HX + T*0.5f, H*0.5f, -side_cz),
                          glm::vec3(T, H, side_w), wall_mat, true));
        out.push_back(Box(glm::vec3(HX + T*0.5f, H*0.5f,  side_cz),
                          glm::vec3(T, H, side_w), wall_mat, true));
    }
}

// As duas luminarias da sala. A posicao delas muda de fase para fase, para
// iluminar o que cada puzzle pede: na fase 1, a faixa fica no centro e o
// pendente na quina oposta a saida; na fase 2, a faixa corre deslocada para o
// lado da saida (clareia o plato e o botao embaixo dele) e o pendente desce
// sobre o botao distante, que de outro modo ficaria no escuro.
//
// Quem le estas posicoes e o shader (luz 1 pontual, luz 2 spotlight) e os dois
// cube maps de sombra, em main.cpp.
static void BuildLamps(std::vector<Instance>& out, int phase)
{
    const float HX = Room::HALF_X;
    const float HZ = Room::HALF_Z;
    const float H  = Room::HEIGHT;

    // Luminaria: material emissivo. Nao recebe iluminacao nem sombra, e e o
    // unico objeto que o jogador le como "a fonte de luz".
    Material lamp_mat = MakeMaterial(0, UV_OBJ, 1.0f, 0.0f, 1.0f, PATTERN_TEXTURE, 1.9f);

    // -----------------------------------------------------------------------
    // Luminarias embutidas no teto.
    //
    // Ficam 1 cm abaixo da face inferior do teto: encostadas exatamente nela,
    // as duas superficies seriam coplanares e brigariam no z-buffer
    // (z-fighting), que e bug listado nominalmente nos criterios.
    //
    // Nao sao solidas e nao entram no passo de profundidade: uma fonte de luz
    // nao projeta sombra de si mesma, e como estao no teto elas sombreariam a
    // sala inteira.
    // -----------------------------------------------------------------------
    {
        const float lamp_y    = H - 0.06f;
        const float strip_len = 2.0f*HX * 0.62f * 0.10f; // 10% do comprimento original
        const float strip_wid = 1.10f * 0.10f;

        // Na fase 2 a faixa sai do centro e vai para o lado da saida: com o
        // plato e o botao embaixo dele a 5,4 m em X, a atenuacao da luz 1
        // (1/(1 + 0,10 d + 0,025 d^2)) deixaria aquele canto com menos de 30%
        // da intensidade se ela ficasse no meio da sala.
        const float lamp_x = (phase == Phase::TWO) ? 2.5f : 0.0f;

        out.push_back(Box(glm::vec3(lamp_x, lamp_y, 0.0f),
                          glm::vec3(strip_len, 0.10f, strip_wid),
                          lamp_mat, false));

        g_LampP0 = glm::vec3(lamp_x - strip_len*0.5f, lamp_y - 0.05f, 0.0f);
        g_LampP1 = glm::vec3(lamp_x + strip_len*0.5f, lamp_y - 0.05f, 0.0f);
    }

    // -----------------------------------------------------------------------
    // Segunda luminaria: pendente em cone na quina oposta a porta.
    // -----------------------------------------------------------------------
    {
        const float cone_d = 2.0f*HX * 0.62f * 0.10f;
        const float cone_h = cone_d * 0.60f;

        // Fase 1: quina oposta a porta. Fase 2: sobre o botao distante, para
        // que o cone de 45 graus caia exatamente sobre a placa.
        glm::vec3 cone_pos = (phase == Phase::TWO)
                           ? glm::vec3(-4.2f, H - 0.55f, 1.6f)
                           : glm::vec3(-HX + 1.1f, H - 0.55f, -HZ + 1.1f);

        Instance cone;
        cone.mesh         = "the_cone";
        cone.pos          = cone_pos;
        cone.yaw          = 0.0f;
        cone.scale        = glm::vec3(cone_d, cone_h, cone_d);
        cone.mat          = lamp_mat;
        cone.solid        = false;
        cone.grabbable    = false;
        cone.casts_shadow = false;
        out.push_back(cone);

        // A luz sai da boca do cone, na base dele.
        g_Lamp2Pos = cone_pos - glm::vec3(0.0f, cone_h*0.5f + 0.03f, 0.0f);
    }
}

// Objetos e botao da FASE 1.
static void BuildPhaseOne(std::vector<Instance>& out)
{
    // -----------------------------------------------------------------------
    // Objetos da fase (M5 - Assets e luz):
    //   - TextureImage0: red_brick_diff_1k.jpg
    //   - TextureImage1: rocky_terrain_02_diff_1k.jpg
    //   - TextureImage2: die_diff.jpg (atlas 6 faces do dado)
    //   - TextureImage3: rubik_diff.jpg (atlas 6 faces do cubo magico)
    //   - TextureImage4: pawn_wood_diff.jpg (madeira torneada do peao)
    // -----------------------------------------------------------------------

    // 1) Tres instancias da MESMA malha "the_die" (dado chanfrado com as 6
    //    faces mapeadas por UV_OBJ), cada uma com sua propria matriz Model:
    //    atende o requisito de instancias de objetos com malha/textura de dado.
    {
        Material die_mat = MakeMaterial(2, UV_OBJ, 1.0f, 0.30f, 44.0f,
                                        PATTERN_TEXTURE, 0.0f, SHADING_PHONG);
        const float die_s[3]   = { 0.34f, 0.30f, 0.38f };
        const float die_yaw[3] = { 0.25f, 0.95f, -0.50f };
        const glm::vec3 die_pos[3] = {
            glm::vec3( 0.2f, die_s[0]*0.5f,  0.4f),
            glm::vec3( 2.4f, die_s[1]*0.5f,  1.9f),
            glm::vec3(-2.6f, die_s[2]*0.5f, -1.7f)
        };
        for (int k = 0; k < 3; ++k)
        {
            Instance die;
            die.mesh         = "the_die";
            die.pos          = die_pos[k];
            die.yaw          = die_yaw[k];
            die.scale        = glm::vec3(die_s[k]);
            die.mat          = die_mat;
            die.solid        = true;
            die.grabbable    = true;
            die.casts_shadow = true;
            die.shape        = SHAPE_BOX;    // tomba de face em face
            out.push_back(die);
        }
    }

    // 2) Duas instancias da malha "the_rubik" (cubo magico 3x3x3 modelado com
    //    sulcos e cantos chanfrados, mapeado com rubik_diff.jpg).
    {
        Material rubik_mat = MakeMaterial(3, UV_OBJ, 1.0f, 0.38f, 56.0f,
                                          PATTERN_TEXTURE, 0.0f, SHADING_PHONG);
        const float rubik_s[2]   = { 0.36f, 0.32f };
        const float rubik_yaw[2] = { -0.40f, 0.75f };
        const glm::vec3 rubik_pos[2] = {
            glm::vec3( 1.5f, rubik_s[0]*0.5f, -1.4f),
            glm::vec3(-1.2f, rubik_s[1]*0.5f,  2.1f)
        };
        for (int k = 0; k < 2; ++k)
        {
            Instance rubik;
            rubik.mesh         = "the_rubik";
            rubik.pos          = rubik_pos[k];
            rubik.yaw          = rubik_yaw[k];
            rubik.scale        = glm::vec3(rubik_s[k]);
            rubik.mat          = rubik_mat;
            rubik.solid        = true;
            rubik.grabbable    = true;
            rubik.casts_shadow = true;
            rubik.shape        = SHAPE_BOX;
            out.push_back(rubik);
        }
    }

    // 3) Duas instancias do peao de xadrez ("the_pawn", gerado por revolucao
    //    com 48 segmentos e 5664 triangulos):
    //    - A primeira usa Blinn-Phong por fragmento (SHADING_PHONG);
    //    - A segunda, posicionada ao lado, usa interpolacao de Gouraud por
    //      vertice (SHADING_GOURAUD), permitindo comparar diretamente os dois
    //      modelos de interpolacao sobre a mesma geometria curva e brilhante.
    {
        const float pawn_h = 0.56f;
        Instance pawn_phong;
        pawn_phong.mesh         = "the_pawn";
        pawn_phong.pos          = glm::vec3(-0.6f, pawn_h*0.5f, -1.2f);
        pawn_phong.yaw          = 0.0f;
        pawn_phong.scale        = glm::vec3(pawn_h);
        pawn_phong.mat          = MakeMaterial(4, UV_OBJ, 1.0f, 0.35f, 48.0f,
                                               PATTERN_TEXTURE, 0.0f, SHADING_PHONG);
        pawn_phong.solid        = true;
        pawn_phong.grabbable    = true;
        pawn_phong.casts_shadow = true;
        // Corpo de revolucao em torno do Y local, base plana em -Y: em pe
        // tomba como caixa; deitado rola em torno do proprio eixo (M8).
        pawn_phong.shape        = SHAPE_PAWN;
        out.push_back(pawn_phong);

        Instance pawn_gouraud = pawn_phong;
        pawn_gouraud.pos          = glm::vec3(-1.4f, pawn_h*0.5f, -1.2f);
        pawn_gouraud.mat          = MakeMaterial(4, UV_OBJ, 1.0f, 0.35f, 48.0f,
                                                 PATTERN_TEXTURE, 0.0f, SHADING_GOURAUD);
        out.push_back(pawn_gouraud);
    }

    // 4) Bloco de alvenaria ("the_cube" com TextureImage0) para manter as 5
    //    imagens de textura ativas em objetos pegaveis da cena.
    {
        const float cs = 0.36f;
        Instance brick_box = Box(glm::vec3(2.8f, cs*0.5f, -0.2f),
                                 glm::vec3(cs),
                                 MakeMaterial(0, UV_OBJ, 1.0f, 0.12f, 20.0f,
                                              PATTERN_TEXTURE, 0.0f, SHADING_PHONG),
                                 true);
        brick_box.yaw          = 0.18f;
        brick_box.grabbable    = true;
        brick_box.casts_shadow = true;
        brick_box.shape        = SHAPE_BOX;
        out.push_back(brick_box);
    }

    // 5) Coelho / boneco CC0 pousado sobre o piso e pegavel na mecanica. A
    //    malha tem bbox_min.y = -0.991, entao a base fica em
    //    pos.y - 0.991*scale.y: pos.y = 0.991*scale.y apoia exatamente em
    //    y = 0 (com pos.y = scale.y ele nascia 2,9 mm acima e caia no
    //    primeiro quadro).
    {
        const float bunny_s = 0.32f;
        Instance bunny;
        bunny.mesh         = "the_bunny";
        bunny.pos          = glm::vec3(-3.8f, 0.991f*bunny_s, 2.4f);
        bunny.yaw          = -0.6f;
        bunny.scale        = glm::vec3(bunny_s);
        bunny.mat          = MakeMaterial(1, UV_PLANAR_XY, 1.0f, 0.18f, 24.0f,
                                          PATTERN_TEXTURE, 0.0f, SHADING_PHONG);
        bunny.solid        = true;
        bunny.grabbable    = true;
        bunny.casts_shadow = true;
        // A malha nao e uma caixa, mas nao rola: tomba e assenta na face da
        // bbox mais proxima, como uma caixa (M8).
        bunny.shape        = SHAPE_BOX;
        out.push_back(bunny);
    }

    // 6) Objeto decorativo flutuante cuja movimentacao e definida por uma curva
    //    de Bezier cubica (SPEC.md e M3): nao e solido nem pode ser pego, e
    //    tambem utiliza interpolacao de Gouraud (SHADING_GOURAUD).
    {
        Instance sphere;
        sphere.mesh         = "the_sphere";
        sphere.pos          = glm::vec3(-4.2f, 2.6f, -3.2f);
        sphere.yaw          = 0.0f;
        sphere.scale        = glm::vec3(0.25f);
        sphere.mat          = MakeMaterial(1, UV_SPHERE, 1.0f, 0.40f, 48.0f,
                                           PATTERN_TEXTURE, 0.0f, SHADING_GOURAUD);
        sphere.solid        = false;
        sphere.grabbable    = false;
        sphere.casts_shadow = true;
        g_BezierInstance = (int)out.size();
        out.push_back(sphere);
    }

    // 6b) Bola pegavel (M8): a mesma malha "the_sphere" (raio 1 no modelo)
    //     com escala 0.18, ou seja, uma bola de 0,18 m de raio. E o objeto
    //     que mostra o rolamento: SHAPE_SPHERE rola em qualquer direcao, sem
    //     deslizar (roll.h). A textura usa UV_SPHERE, que e calculada nas
    //     coordenadas do MODELO, entao o padrao gira junto com a bola e o
    //     rolamento fica visivel. Tijolo (TextureImage0) e Phong para nao
    //     confundir com a esfera da Bezier (rocha, Gouraud).
    //
    //     Vem DEPOIS da esfera da Bezier: quem procura a primeira "the_sphere"
    //     continua achando a decorativa, e g_BezierInstance nao muda.
    //     Posicao: piso livre na frente da parede +Z, longe do spawn do
    //     jogador (-4.6, 0, 0), do botao e dos outros objetos.
    {
        const float ball_r = 0.18f;
        Instance ball;
        ball.mesh         = "the_sphere";
        ball.pos          = glm::vec3(0.9f, ball_r, 3.2f);
        ball.yaw          = 0.0f;
        ball.scale        = glm::vec3(ball_r);
        ball.mat          = MakeMaterial(0, UV_SPHERE, 1.0f, 0.25f, 32.0f,
                                         PATTERN_TEXTURE, 0.0f, SHADING_PHONG);
        ball.solid        = true;
        ball.grabbable    = true;
        ball.casts_shadow = true;
        ball.shape        = SHAPE_SPHERE;
        out.push_back(ball);
    }

    // 7) Botao do puzzle (M6), na LATERAL ESQUERDA da sala (-Z, olhando da
    //    posicao inicial para a saida) e no lado oposto a ela em X. Antes
    //    ficava a 1,5 m da saida, e o mesmo objeto que abria a porta servia de
    //    escada; agora apertar o botao e subir sao duas tarefas em pontos
    //    distantes da sala, cada uma com o seu objeto.
    AddButton(out, glm::vec3(-3.2f, 0.0f, -3.4f), Puzzle::MIN_ACTIVATE_HEIGHT, 0.0f);

    // Curva de Bezier da esfera decorativa: "S" tridimensional na metade
    // superior da sala, longe das paredes e do vao da saida.
    g_BezierP[0] = glm::vec3(-4.2f, 2.6f, -3.2f);
    g_BezierP[1] = glm::vec3( 1.5f, 3.6f, -1.6f);
    g_BezierP[2] = glm::vec3(-1.5f, 2.0f,  1.6f);
    g_BezierP[3] = glm::vec3( 4.2f, 3.0f,  3.2f);
}

// ---------------------------------------------------------------------------
// FASE 2 (M9). Mesma casca de sala, com tres mudancas:
//
//   1. Um PLATO preso na parede +X, logo abaixo do vao da saida, no terco da
//      altura da parede (1,40 m). Ele e o degrau final para a saida e, de
//      quebra, o teto do primeiro botao.
//   2. DOIS botoes, e a porta so abre com os dois ativos ao mesmo tempo:
//      - botao A, embaixo do plato: o objeto precisa ter 1,00 m ou mais para
//        ativar e caber nos 1,28 m livres embaixo dele. Encaixar o objeto
//        nessa folga de 28 cm e a graca da fase: com a perspectiva forcada, o
//        tamanho vem da distancia de onde o jogador solta;
//      - botao B, no lado oposto da sala (-X), como o da fase 1.
//   3. Menos objetos: dois peoes, um dado e o coelho flutuando na curva de
//      Bezier no lugar da esfera. Sao tres pegaveis para tres tarefas (botao
//      A, botao B e o degrau para subir no plato), entao cada um tem o seu
//      lugar, em vez de sobrarem dez como na fase 1.
// ---------------------------------------------------------------------------
static void BuildPhaseTwo(std::vector<Instance>& out)
{
    // --- plato em balanco na parede da saida ---
    {
        const float cx = 0.5f * (Platform::X_NEAR + Platform::X_FAR);
        const float cy = Platform::TOP - Platform::THICKNESS*0.5f;

        // Textura de tijolo (TextureImage0) com UV_WORLD: o texel fica
        // quadrado e do mesmo tamanho do das paredes, entao a prateleira le
        // como parte da alvenaria e nao como uma caixa solta.
        Instance slab = Box(glm::vec3(cx, cy, 0.0f),
                            glm::vec3(Platform::DEPTH, Platform::THICKNESS, Platform::WIDTH),
                            MakeMaterial(0, UV_WORLD, 1.0f, 0.10f, 22.0f,
                                         PATTERN_TEXTURE, 0.0f, SHADING_PHONG),
                            true);

        // PROJETA sombra, ao contrario do resto da casca da sala. A casca nao
        // projeta porque teto e paredes sozinhos escureceriam o interior
        // inteiro (ver scene.h); o plato e outra coisa: e um movel dentro da
        // sala, e uma prateleira sem sombra embaixo flutua, nao pesa.
        //
        // Com a luz 1 em x = 2,5 e o plato comecando em x = 4,8 a 1,40 m de
        // altura, a sombra da borda chega ao piso em x = 6,0, ou seja, cobre
        // toda a faixa embaixo dele, inclusive o botao A. A placa continua
        // legivel porque o ambiente hemisferico NAO e cortado por sombra: o
        // verde do botao ativo cai de rgb(114, 217, 130) para
        // rgb(67, 129, 78), escuro mas inconfundivel. A espessura de 12 cm e
        // bem maior que o bias do mapa de sombra (no maximo 6 cm), entao a
        // laje nao vaza luz.
        slab.casts_shadow = true;
        out.push_back(slab);
    }

    // --- objetos pegaveis: dois peoes e um dado ---
    {
        // Peoes: um com Blinn-Phong por fragmento e outro com Gouraud por
        // vertice, mantendo a comparacao entre os dois modelos de
        // interpolacao sobre a mesma geometria curva (M5).
        const float pawn_h = 0.60f;
        Instance pawn;
        pawn.mesh         = "the_pawn";
        pawn.pos          = glm::vec3(2.0f, pawn_h*0.5f, -2.6f);
        pawn.yaw          = 0.30f;
        pawn.scale        = glm::vec3(pawn_h);
        pawn.mat          = MakeMaterial(4, UV_OBJ, 1.0f, 0.35f, 48.0f,
                                         PATTERN_TEXTURE, 0.0f, SHADING_PHONG);
        pawn.solid        = true;
        pawn.grabbable    = true;
        pawn.casts_shadow = true;
        pawn.shape        = SHAPE_PAWN;
        out.push_back(pawn);

        Instance pawn_gouraud = pawn;
        pawn_gouraud.pos   = glm::vec3(-0.8f, 0.52f*0.5f, 2.4f);
        pawn_gouraud.scale = glm::vec3(0.52f);
        pawn_gouraud.yaw   = -0.45f;
        pawn_gouraud.mat   = MakeMaterial(4, UV_OBJ, 1.0f, 0.35f, 48.0f,
                                          PATTERN_TEXTURE, 0.0f, SHADING_GOURAUD);
        out.push_back(pawn_gouraud);

        // Dado: a peca em forma de caixa, que serve de degrau para o plato.
        const float die_s = 0.36f;
        Instance die;
        die.mesh         = "the_die";
        die.pos          = glm::vec3(0.6f, die_s*0.5f, -0.8f);
        die.yaw          = 0.22f;
        die.scale        = glm::vec3(die_s);
        die.mat          = MakeMaterial(2, UV_OBJ, 1.0f, 0.30f, 44.0f,
                                        PATTERN_TEXTURE, 0.0f, SHADING_PHONG);
        die.solid        = true;
        die.grabbable    = true;
        die.casts_shadow = true;
        die.shape        = SHAPE_BOX;
        out.push_back(die);
    }

    // --- boneco da fotogrametria, no canto +X/-Z (M10) ---
    {
        // Unico objeto da cena que vem de digitalizacao: malha reconstruida no
        // Meshroom a partir de fotos de um boneco, com a textura vinda do
        // atlas da propria reconstrucao (TextureImage5).
        //
        // Fica no canto oposto ao pendente, longe do plato (z de -1,1 a 1,1),
        // do botao A e do dado, mas e um objeto como os outros: pode ser
        // pego, escalado e usado no puzzle. Virado para o meio da sala
        // (a malha nasce olhando para +X, dai o yaw negativo).
        const float mario_h = 0.45f;
        Instance mario;
        mario.mesh         = "the_mario";
        mario.pos          = glm::vec3(5.2f, mario_h*0.5f, -3.7f);
        mario.yaw          = -2.5f;
        mario.scale        = glm::vec3(mario_h);
        mario.mat          = MakeMaterial(5, UV_OBJ, 1.0f, 0.12f, 18.0f,
                                          PATTERN_TEXTURE, 0.0f, SHADING_PHONG);
        mario.solid        = true;
        mario.grabbable    = true;
        mario.casts_shadow = true;
        // Boneco, nao corpo de revolucao: tomba e fica deitado, mas nao rola
        // (SHAPE_PAWN o faria rolar em torno do eixo quando deitado).
        mario.shape        = SHAPE_BOX;
        out.push_back(mario);
    }

    // --- coelho flutuando na curva de Bezier, no lugar da esfera ---
    {
        const float bunny_s = 0.22f;
        Instance bunny;
        bunny.mesh         = "the_bunny";
        bunny.pos          = glm::vec3(0.0f, 2.6f, 0.0f); // BezierInit reposiciona
        bunny.yaw          = 0.0f;
        bunny.scale        = glm::vec3(bunny_s);
        bunny.mat          = MakeMaterial(1, UV_PLANAR_XY, 1.0f, 0.18f, 24.0f,
                                          PATTERN_TEXTURE, 0.0f, SHADING_GOURAUD);
        bunny.solid        = false;
        bunny.grabbable    = false;
        bunny.casts_shadow = true;
        g_BezierInstance = (int)out.size();
        out.push_back(bunny);
    }

    // Curva do coelho: passa pelo meio da sala, acima da area de caminhada,
    // sem atravessar o plato (x >= 4,8 e y em [1,28; 1,40]) nem o vao da
    // saida (x >= 6,0 e y >= 2,2).
    g_BezierP[0] = glm::vec3(-4.0f, 2.4f,  2.8f);
    g_BezierP[1] = glm::vec3( 0.2f, 3.5f,  1.0f);
    g_BezierP[2] = glm::vec3( 1.0f, 2.1f, -2.2f);
    g_BezierP[3] = glm::vec3( 3.8f, 3.0f, -3.0f);

    // --- botao A: embaixo do plato, com a folga dele como teto ---
    AddButton(out, glm::vec3(0.5f*(Platform::X_NEAR + Platform::X_FAR), 0.0f, 0.0f),
              Puzzle::MIN_ACTIVATE_HEIGHT, Platform::UNDER);

    // --- botao B: lado oposto da sala, sob o pendente em cone ---
    AddButton(out, glm::vec3(-4.2f, 0.0f, 1.6f), Puzzle::MIN_ACTIVATE_HEIGHT, 0.0f);
}

glm::vec3 ScenePlayerSpawn(int phase)
{
    // Fase 1: perto da parede -X, olhando para +X (as caixas e o vao da
    // saida). Fase 2: mesma parede, deslocado em -Z para nao nascer em cima do
    // botao B, que fica em (-4,2; 1,6).
    if (phase == Phase::TWO)
        return glm::vec3(-4.6f, 0.0f, -2.6f);

    return glm::vec3(-4.6f, 0.0f, 0.0f);
}

void BuildScene(std::vector<Instance>& out, int phase)
{
    out.clear();
    g_Buttons.clear();
    g_BezierInstance = -1;
    g_DoorInstance   = -1;

    BuildShell(out);
    BuildLamps(out, phase);

    if (phase == Phase::TWO) BuildPhaseTwo(out);
    else                     BuildPhaseOne(out);
}
