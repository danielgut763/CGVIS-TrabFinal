// Testes do M9 (duas fases) sem janela: geometria do plato, logica dos dois
// botoes, o encaixe do objeto na folga embaixo do plato, solvabilidade das
// duas fases de ponta a ponta e o cronometro total.
//
// O jogador e movido pelos mesmos UpdatePlayer/UpdateFallingObjects/LevelUpdate
// do jogo, com o passo fixo de main.cpp. Os objetos sao POSICIONADOS no lugar
// da solucao (em vez de simular a mecanica de pegar, que depende do mouse):
// o que se prova aqui e que a solucao pretendida existe e funciona, e que o
// tamanho que a perspectiva forcada tem de produzir realmente cabe.

#include <cstdarg>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <string>

#include "scene.h"
#include "physics.h"
#include "level.h"
#include "player.h"
#include "grab.h"
#include "rigid.h"

static int g_fails = 0;

static void Check(const char* name, bool ok, const char* fmt, ...)
{
    char msg[700];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);

    printf("[%s] %-4s %s\n", ok ? "OK" : "FALHOU", name, msg);
    if (!ok) ++g_fails;
}

// ---------------------------------------------------------------------------
// Harness.
// ---------------------------------------------------------------------------
static LevelState  L;
static Player      P;
static int         g_held = -1;
static float       g_acc  = 0.0f;
static const float FS     = PhysicsConfig::FIXED_STEP;
static const PlayerInput NONE = { false, false, false, false, false };

static AABB BoxOf(int i)
{
    glm::vec3 a, b;
    GetMeshLocalBBox(g_Instances[i].mesh, &a, &b);
    return InstanceCollisionBox(i, a, b);
}

static std::vector<AABB> SolidBoxes()
{
    std::vector<AABB> v;
    for (size_t i = 0; i < g_Instances.size(); ++i)
        if (g_Instances[i].solid) v.push_back(BoxOf((int)i));
    return v;
}

// Um quadro do jogo, na mesma ordem de main.cpp: jogador, sub-passos de fisica
// com passo fixo, logica da fase.
static void Frame(float fdt, bool move_player = false, PlayerInput in = NONE)
{
    if (move_player)
        UpdatePlayer(P, in, 0.0f, SolidBoxes(), fdt);

    AABB player_box = PlayerAABB(P);

    g_acc += fdt;
    int n = 0;
    while (g_acc >= FS && n < PhysicsConfig::MAX_SUBSTEPS)
    {
        UpdateFallingObjects(g_held, player_box, FS);
        g_acc -= FS;
        ++n;
    }
    if (g_acc >= FS)
        g_acc = 0.0f;

    LevelUpdate(L, g_held, PlayerAABB(P), fdt);
}

static void LoadPhase(int phase, float carried = 0.0f)
{
    BuildScene(g_Instances, phase);
    LevelInit(L, phase, carried);
    PlayerInit(P, ScenePlayerSpawn(phase));
    g_held = -1;
    g_acc  = 0.0f;
}

static void Put(int i, const glm::vec3& p, float s)
{
    Instance& in = g_Instances[i];
    in.pos   = p;
    in.scale = glm::vec3(s);
    in.yaw   = 0.0f;
    in.tilt  = glm::mat4(1.0f);
    in.vel   = glm::vec3(0.0f);
    in.body  = BodyState();
}

// Deixa um objeto apoiado no piso com a base em y = 0, escala "s".
static void PutOnFloor(int i, float x, float z, float s)
{
    glm::vec3 a, b;
    GetMeshLocalBBox(g_Instances[i].mesh, &a, &b);
    Put(i, glm::vec3(x, -a.y * s, z), s);
}

static int FindMesh(const char* mesh, int nth = 0, bool grabbable_only = true)
{
    for (size_t i = 0; i < g_Instances.size(); ++i)
        if (g_Instances[i].mesh == mesh && (!grabbable_only || g_Instances[i].grabbable))
            if (nth-- == 0) return (int)i;
    return -1;
}

static int CountGrabbable()
{
    int n = 0;
    for (size_t i = 0; i < g_Instances.size(); ++i)
        if (g_Instances[i].grabbable) ++n;
    return n;
}

// Maior sobreposicao entre as caixas de dois objetos quaisquer (so pegaveis
// contra cenario e contra outros pegaveis), para pegar objeto nascendo dentro
// da parede ou do plato.
static float WorstOverlap()
{
    float worst = 0.0f;
    for (size_t i = 0; i < g_Instances.size(); ++i)
    {
        if (!g_Instances[i].grabbable) continue;
        AABB a = BoxOf((int)i);

        for (size_t j = 0; j < g_Instances.size(); ++j)
        {
            if (i == j || !g_Instances[j].solid) continue;
            AABB b = BoxOf((int)j);

            float ox = std::min(a.max.x, b.max.x) - std::max(a.min.x, b.min.x);
            float oy = std::min(a.max.y, b.max.y) - std::max(a.min.y, b.min.y);
            float oz = std::min(a.max.z, b.max.z) - std::max(a.min.z, b.min.z);
            if (ox > 0.0f && oy > 0.0f && oz > 0.0f)
                worst = std::max(worst, std::min(ox, std::min(oy, oz)));
        }
    }
    return worst;
}

static bool AnyNaN()
{
    for (size_t i = 0; i < g_Instances.size(); ++i)
    {
        const glm::vec3& p = g_Instances[i].pos;
        if (p.x != p.x || p.y != p.y || p.z != p.z) return true;
    }
    return (P.pos.x != P.pos.x) || (P.pos.y != P.pos.y) || (P.pos.z != P.pos.z);
}

// Sobe uma escada de patamares e entra no vao da saida. "levels" sao as
// alturas dos degraus em ordem; o ultimo pulo e para dentro do corredor.
// Devolve o numero de quadros gastos.
static int ClimbAndExit(const float* levels, int level_count, float jump_from_x,
                        float dt, int max_frames)
{
    const PlayerInput fw = {1,0,0,0,0}, fj = {1,0,0,0,1}, ju = {0,0,0,0,1};
    int step = 0;
    int k = 0;

    for (; k < max_frames && !L.won; ++k)
    {
        PlayerInput in = NONE;

        if (step < level_count)
        {
            if (P.on_ground && P.pos.y > levels[step] - 0.01f) ++step;
            if (step < level_count)
            {
                if (P.on_ground)                            in = ju;
                else if (P.pos.y > levels[step] + 0.02f)     in = fw;
            }
        }
        if (step >= level_count)
            in = (P.pos.x > jump_from_x && P.on_ground) ? fj : fw;

        Frame(dt, true, in);
    }
    return k;
}

// ---------------------------------------------------------------------------
// a) Fase 1: o botao mudou de lugar (lateral esquerda, longe da saida) e a
//    fase continua vencivel, agora com um objeto no botao e outros dois
//    servindo de escada do outro lado da sala.
// ---------------------------------------------------------------------------
static void CaseA()
{
    LoadPhase(Phase::ONE);

    bool one_button = (g_Buttons.size() == 1);
    glm::vec3 bc    = g_Buttons.empty() ? glm::vec3(0.0f) : g_Buttons[0].center;

    // Longe da saida (+X, em x = 6) e na lateral -Z.
    bool far_from_exit = (Room::HALF_X - bc.x) > 8.0f;
    bool on_side       = bc.z < -2.5f;

    Check("a1", one_button && far_from_exit && on_side,
          "fase 1: %d botao(oes), centro=(%.2f, %.2f), distancia da saida %.2f m",
          (int)g_Buttons.size(), bc.x, bc.z, Room::HALF_X - bc.x);

    // Nada sobre o botao: porta fechada.
    for (int k = 0; k < 120; ++k) Frame(1.0f/120.0f);
    bool closed = (L.door_offset == 0.0f) && !L.all_active;

    // Bloco de alvenaria aumentado para 1,2 m sobre o botao: abre.
    int brick = FindMesh("the_cube");
    PutOnFloor(brick, bc.x, bc.z, 1.2f);
    for (int k = 0; k < 400; ++k) Frame(1.0f/120.0f);

    bool opened = L.all_active && L.door_offset > Puzzle::DOOR_TRAVEL - 0.01f;
    Check("a2", closed && opened,
          "porta fechada sem nada (offset %.2f) e aberta com o bloco de 1,2 m (offset %.2f, botao verde=%d)",
          0.0f, L.door_offset, (int)L.all_active);

    // Escada do lado da saida: cubo magico de 0,85 m e dado de 1,5 m.
    int die = FindMesh("the_die"), rubik = FindMesh("the_rubik");
    PutOnFloor(die,   5.2f, 0.0f, 1.5f);
    PutOnFloor(rubik, 3.9f, 0.0f, 0.85f);
    PlayerInit(P, glm::vec3(2.3f, 0.0f, 0.0f));
    for (int k = 0; k < 200; ++k) Frame(1.0f/120.0f);

    const float levels[2] = { 0.85f, 1.5f };
    int frames = ClimbAndExit(levels, 2, 4.95f, 1.0f/120.0f, 3000);

    Check("a3", L.won && !AnyNaN(),
          "fase 1 vencida=%d em %.1f s de jogo (%d quadros), jogador=(%.2f, %.2f, %.2f), game_won=%d",
          (int)L.won, L.win_time, frames, P.pos.x, P.pos.y, P.pos.z, (int)L.game_won);

    // Vencer a fase 1 NAO encerra o jogo: ha uma segunda fase.
    Check("a4", L.won && !L.game_won && L.phase == Phase::ONE,
          "fase 1 concluida sem terminar o jogo (phase=%d, game_won=%d): main.cpp carrega a fase 2",
          L.phase, (int)L.game_won);
}

// ---------------------------------------------------------------------------
// b) Fase 2: geometria. Plato preso na parede da saida, no terco da altura,
//    com os dois botoes e o acervo de objetos pedido.
// ---------------------------------------------------------------------------
static void CaseB()
{
    LoadPhase(Phase::TWO);

    // O plato: procura a caixa solida do cenario cujo topo esta na altura
    // Platform::TOP, encostada na parede +X.
    int slab = -1;
    for (size_t i = 0; i < g_Instances.size(); ++i)
    {
        if (g_Instances[i].grabbable || !g_Instances[i].solid) continue;
        AABB b = BoxOf((int)i);
        if (std::fabs(b.max.y - Platform::TOP) < 1e-3f &&
            b.max.x >= Room::HALF_X - 1e-3f && b.min.x > 0.0f)
            slab = (int)i;
    }

    bool found = (slab >= 0);
    AABB sb;
    sb.min = glm::vec3(0.0f);
    sb.max = glm::vec3(0.0f);
    if (found) sb = BoxOf(slab);

    bool third   = std::fabs(Platform::TOP - Room::HEIGHT/3.0f) < 1e-4f;
    bool legless = found && sb.min.y > 1.0f;              // em balanco: nada embaixo
    bool below_exit = found && sb.max.y < Room::EXIT_Y0;  // abaixo do vao da saida
    bool wider   = found && (sb.max.z - sb.min.z) > Room::EXIT_WIDTH;

    Check("b1", found && third && legless && below_exit && wider,
          "plato x=[%.2f, %.2f] y=[%.2f, %.2f] z=[%.2f, %.2f]: topo em 1/3 da parede=%d, sem pes=%d, abaixo do vao=%d, mais largo que o vao=%d",
          sb.min.x, sb.max.x, sb.min.y, sb.max.y, sb.min.z, sb.max.z,
          (int)third, (int)legless, (int)below_exit, (int)wider);

    // Dois botoes: um embaixo do plato (com folga) e um no lado oposto.
    bool two = (g_Buttons.size() == 2);
    bool under = false, opposite = false;
    if (two)
    {
        const ButtonSpec& a = g_Buttons[0];
        const ButtonSpec& b = g_Buttons[1];

        under = a.clearance > 0.0f
             && std::fabs(a.clearance - Platform::UNDER) < 1e-4f
             && found
             && a.center.x - 0.5f*a.size >= sb.min.x - 1e-3f
             && a.center.x + 0.5f*a.size <= sb.max.x + 1e-3f;

        opposite = (b.clearance == 0.0f) && (b.center.x < -2.0f);
    }

    Check("b2", two && under && opposite,
          "%d botoes: A em (%.2f, %.2f) com folga %.2f m embaixo do plato=%d; B em (%.2f, %.2f) no lado oposto=%d",
          (int)g_Buttons.size(),
          two ? g_Buttons[0].center.x : 0.0f, two ? g_Buttons[0].center.z : 0.0f,
          two ? g_Buttons[0].clearance : 0.0f, (int)under,
          two ? g_Buttons[1].center.x : 0.0f, two ? g_Buttons[1].center.z : 0.0f,
          (int)opposite);

    // Acervo: dois peoes, um dado, o boneco da fotogrametria (M10) e o coelho
    // flutuante (nao pegavel).
    int pawns = 0, dice = 0, marios = 0;
    for (size_t i = 0; i < g_Instances.size(); ++i)
        if (g_Instances[i].grabbable)
        {
            if (g_Instances[i].mesh == "the_pawn")  ++pawns;
            if (g_Instances[i].mesh == "the_die")   ++dice;
            if (g_Instances[i].mesh == "the_mario") ++marios;
        }

    bool bunny_floats = g_BezierInstance >= 0
                     && g_Instances[g_BezierInstance].mesh == "the_bunny"
                     && !g_Instances[g_BezierInstance].grabbable
                     && !g_Instances[g_BezierInstance].solid;

    Check("b3", pawns == 2 && dice == 1 && marios == 1 && CountGrabbable() == 4 && bunny_floats,
          "%d peoes + %d dado + %d boneco = %d pegaveis; coelho na curva de Bezier (instancia %d) flutuando e nao pegavel=%d",
          pawns, dice, marios, CountGrabbable(), g_BezierInstance, (int)bunny_floats);

    // O boneco e o unico asset digitalizado: fica num canto livre da sala,
    // com a textura do proprio atlas da reconstrucao e projetando sombra.
    bool mario_ok = false;
    for (size_t i = 0; i < g_Instances.size(); ++i)
    {
        const Instance& m = g_Instances[i];
        if (m.mesh != "the_mario")
            continue;
        bool corner = m.pos.x > Room::HALF_X - 1.5f && m.pos.z < -Room::HALF_Z + 1.5f;
        bool clear_of_platform = m.pos.z < -Platform::WIDTH*0.5f - 0.5f;
        mario_ok = corner && clear_of_platform && m.solid && m.casts_shadow
                && m.mat.pattern == PATTERN_TEXTURE && m.mat.texture_id == 5
                && m.shape == SHAPE_BOX;
        Check("b3b", mario_ok,
              "boneco em (%.2f, %.2f, %.2f) no canto=%d, livre do plato=%d, solido=%d, "
              "projeta sombra=%d, textura %d, forma %d",
              m.pos.x, m.pos.y, m.pos.z, (int)corner, (int)clear_of_platform,
              (int)m.solid, (int)m.casts_shadow, m.mat.texture_id, m.shape);
    }

    // Luzes: as duas luminarias existem e cada botao fica no alcance de uma
    // delas (atenuacao da luz 1 = 1/(1 + 0,1 d + 0,025 d^2); o cone da luz 2
    // tem 45 graus de abertura).
    glm::vec3 lamp1 = (g_LampP0 + g_LampP1) * 0.5f;
    float d1 = 0.0f, spot = 0.0f;
    if (g_Buttons.size() == 2)
    {
        glm::vec3 va = g_Buttons[0].center - lamp1;
        d1 = std::sqrt(va.x*va.x + va.y*va.y + va.z*va.z);

        glm::vec3 vb = g_Buttons[1].center - g_Lamp2Pos;
        float hdist = std::sqrt(vb.x*vb.x + vb.z*vb.z);
        spot = hdist;  // o cone aponta para baixo: a 45 graus, raio = altura
    }
    float att1 = 1.0f / (1.0f + 0.10f*d1 + 0.025f*d1*d1);
    bool lit_a = att1 > 0.35f;
    bool lit_b = spot < g_Lamp2Pos.y;  // dentro do cone de 45 graus no piso

    Check("b4", lit_a && lit_b,
          "botao A a %.2f m da luz 1 (atenuacao %.2f) e botao B a %.2f m do eixo do cone, que ilumina um raio de %.2f m no piso",
          d1, att1, spot, g_Lamp2Pos.y);

    // Nada nasce dentro da parede, do piso ou do plato.
    for (int k = 0; k < 600; ++k) Frame(1.0f/120.0f);
    float worst = WorstOverlap();
    Check("b5", worst < 0.005f && !AnyNaN(),
          "cena da fase 2 parada por 5 s: maior sobreposicao %.4f m, sem NaN=%d",
          worst, (int)!AnyNaN());
}

// ---------------------------------------------------------------------------
// c) Fase 2: a porta so abre com os DOIS botoes ativos ao mesmo tempo.
// ---------------------------------------------------------------------------
static void CaseC()
{
    LoadPhase(Phase::TWO);

    const glm::vec3 a = g_Buttons[0].center;  // embaixo do plato
    const glm::vec3 b = g_Buttons[1].center;  // lado oposto

    int pawn_a = FindMesh("the_pawn", 0);
    int pawn_b = FindMesh("the_pawn", 1);

    // So o botao A.
    PutOnFloor(pawn_a, a.x, a.z, 1.20f);
    for (int k = 0; k < 400; ++k) Frame(1.0f/120.0f);
    bool only_a = L.buttons[0].active && !L.buttons[1].active
               && !L.all_active && L.door_offset < 0.01f;

    // So o botao B (tira o A do lugar).
    PutOnFloor(pawn_a, 0.0f, -3.5f, 1.20f);
    PutOnFloor(pawn_b, b.x, b.z, 1.20f);
    for (int k = 0; k < 400; ++k) Frame(1.0f/120.0f);
    bool only_b = !L.buttons[0].active && L.buttons[1].active
               && !L.all_active && L.door_offset < 0.01f;

    // Os dois.
    PutOnFloor(pawn_a, a.x, a.z, 1.20f);
    for (int k = 0; k < 400; ++k) Frame(1.0f/120.0f);
    bool both = L.all_active && L.door_offset > Puzzle::DOOR_TRAVEL - 0.01f;

    // Tirando um deles, a porta fecha de novo.
    PutOnFloor(pawn_b, 0.0f, 3.0f, 1.20f);
    for (int k = 0; k < 600; ++k) Frame(1.0f/120.0f);
    bool closes = !L.all_active && L.door_offset < 0.01f;

    Check("c1", only_a && only_b && both && closes,
          "so A=%d, so B=%d, os dois abrem=%d (offset %.2f), soltando um fecha=%d",
          (int)only_a, (int)only_b, (int)both, Puzzle::DOOR_TRAVEL, (int)closes);
}

// ---------------------------------------------------------------------------
// d) O encaixe embaixo do plato: o objeto tem de ser alto o bastante para
//    ativar (>= MIN_ACTIVATE_HEIGHT) e baixo o bastante para caber na folga
//    (Platform::UNDER). Objeto baixo acende ambar; objeto alto nao cabe.
// ---------------------------------------------------------------------------
static void CaseD()
{
    LoadPhase(Phase::TWO);
    const glm::vec3 a = g_Buttons[0].center;
    int pawn = FindMesh("the_pawn", 0);

    // 1) Objeto curto: aperta a placa, mas nao ativa.
    PutOnFloor(pawn, a.x, a.z, 0.60f);
    for (int k = 0; k < 400; ++k) Frame(1.0f/120.0f);
    bool light = L.buttons[0].pressed && !L.buttons[0].active;
    float h_short = BoxOf(pawn).max.y - BoxOf(pawn).min.y;

    // 2) Objeto na folga: ativa e fica embaixo do plato.
    PutOnFloor(pawn, a.x, a.z, 1.20f);
    for (int k = 0; k < 400; ++k) Frame(1.0f/120.0f);
    AABB fit = BoxOf(pawn);
    bool fits = L.buttons[0].active
             && fit.max.y <= Platform::UNDER + 1e-3f
             && std::fabs(fit.min.y) < 0.01f;

    // 3) Objeto alto demais: a mecanica recusa soltar ali. O teste e o MESMO
    //    que grab.cpp faz antes de largar o objeto (AABBOverlapsAny contra as
    //    caixas solidas, collisions.cpp): com 1,60 m a caixa invade o plato,
    //    entao o jogador ve "SEM ESPACO" e o objeto nao fica embaixo dele.
    //    Com 1,20 m a mesma conta aceita a posicao.
    std::vector<AABB> others;
    for (size_t i = 0; i < g_Instances.size(); ++i)
        if (g_Instances[i].solid && (int)i != pawn)
            others.push_back(BoxOf((int)i));

    glm::vec3 lo, hi;
    GetMeshLocalBBox(g_Instances[pawn].mesh, &lo, &hi);

    Instance probe = g_Instances[pawn];
    probe.vel  = glm::vec3(0.0f);
    probe.body = BodyState();

    probe.scale = glm::vec3(1.60f);
    probe.pos   = glm::vec3(a.x, -lo.y * 1.60f, a.z);
    AABB tall   = InstanceCollisionBox(probe, pawn, lo, hi);
    bool tall_blocked = AABBOverlapsAny(AABBExpand(tall, -GrabConfig::PLACE_MARGIN),
                                        others, -1);

    probe.scale = glm::vec3(1.20f);
    probe.pos   = glm::vec3(a.x, -lo.y * 1.20f, a.z);
    AABB ok_box = InstanceCollisionBox(probe, pawn, lo, hi);
    bool fit_free = !AABBOverlapsAny(AABBExpand(ok_box, -GrabConfig::PLACE_MARGIN),
                                     others, -1);

    Check("d1", light && fits && tall_blocked && fit_free,
          "peao de %.2f m so acende ambar=%d; de %.2f m cabe na folga de %.2f m e ativa=%d; soltar com 1,60 m e recusado=%d (topo %.2f invade o plato) e com 1,20 m e aceito=%d",
          h_short, (int)light, fit.max.y - fit.min.y, Platform::UNDER, (int)fits,
          (int)tall_blocked, tall.max.y, (int)fit_free);

    // A folga util e estreita de proposito: e a graca do puzzle.
    float window = Platform::UNDER - Puzzle::MIN_ACTIVATE_HEIGHT;
    Check("d2", window > 0.10f && window < 0.60f,
          "folga util do encaixe: de %.2f a %.2f m (janela de %.0f cm)",
          Puzzle::MIN_ACTIVATE_HEIGHT, Platform::UNDER, window*100.0f);
}

// ---------------------------------------------------------------------------
// e) Fase 2 de ponta a ponta, com o cronometro somando as duas fases:
//    peao embaixo do plato, peao no botao distante, dado de degrau, subir no
//    plato e entrar no vao da saida.
// ---------------------------------------------------------------------------
static void CaseE()
{
    const float phase1_time = 42.0f;   // tempo que a fase 1 teria levado
    LoadPhase(Phase::TWO, phase1_time);

    const glm::vec3 a = g_Buttons[0].center;
    const glm::vec3 b = g_Buttons[1].center;

    int pawn_a = FindMesh("the_pawn", 0);
    int pawn_b = FindMesh("the_pawn", 1);
    int die    = FindMesh("the_die",  0);

    // Os dois botoes.
    PutOnFloor(pawn_a, a.x, a.z, 1.20f);
    PutOnFloor(pawn_b, b.x, b.z, 1.20f);

    // Degrau para o plato: dado de 0,85 m na frente dele. O jogador pula do
    // piso para o dado (0,85 < 0,96 m de pulo) e do dado para o plato
    // (1,40 - 0,85 = 0,55 m).
    PutOnFloor(die, Platform::X_NEAR - 0.55f, 0.0f, 0.85f);

    PlayerInit(P, glm::vec3(2.6f, 0.0f, 0.0f));
    for (int k = 0; k < 300; ++k) Frame(1.0f/120.0f);

    bool door_open = L.all_active && L.door_offset > Puzzle::DOOR_TRAVEL - 0.01f;

    const float levels[2] = { 0.85f, Platform::TOP };
    int frames = ClimbAndExit(levels, 2, Platform::X_NEAR + 0.30f, 1.0f/120.0f, 4000);

    float total = LevelTotalTime(L);
    bool timing = std::fabs(total - (phase1_time + L.win_time)) < 1e-3f;

    Check("e1", door_open && L.won && L.game_won && !AnyNaN(),
          "fase 2 vencida=%d (porta aberta=%d, %d quadros), jogador=(%.2f, %.2f, %.2f), jogo concluido=%d",
          (int)L.won, (int)door_open, frames, P.pos.x, P.pos.y, P.pos.z, (int)L.game_won);

    Check("e2", timing,
          "cronometro: fase 1 %.0f s + fase 2 %.1f s = total %.1f s",
          L.carried, L.win_time, total);
}

// ---------------------------------------------------------------------------
// f) Reinicio (tecla N) e troca de fase: o tempo da fase zera, o das fases
//    anteriores continua, e o estado dos botoes e dos objetos volta ao inicio.
// ---------------------------------------------------------------------------
static void CaseF()
{
    LoadPhase(Phase::TWO, 30.0f);

    const glm::vec3 a = g_Buttons[0].center;
    int pawn = FindMesh("the_pawn", 0);
    std::vector<Instance> start = g_Instances;

    PutOnFloor(pawn, a.x, a.z, 1.20f);
    for (int k = 0; k < 400; ++k) Frame(1.0f/120.0f);
    bool was_active = L.buttons[0].active;
    float before = L.elapsed;

    LevelRestart(L);

    bool reset_scene = (g_Instances.size() == start.size());
    for (size_t i = 0; i < g_Instances.size() && reset_scene; ++i)
    {
        if (!g_Instances[i].grabbable) continue;
        glm::vec3 d = g_Instances[i].pos - start[i].pos;
        if (std::fabs(d.x) + std::fabs(d.y) + std::fabs(d.z) > 1e-4f ||
            std::fabs(g_Instances[i].scale.x - start[i].scale.x) > 1e-4f ||
            g_Instances[i].body.motion != MOTION_REST)
            reset_scene = false;
    }

    bool clock_ok = (L.elapsed == 0.0f) && std::fabs(L.carried - 30.0f) < 1e-4f
                 && L.phase == Phase::TWO && !L.won && !L.game_won;
    bool buttons_ok = L.buttons.size() == g_Buttons.size()
                   && !L.buttons[0].active && !L.all_active;

    Check("f1", was_active && reset_scene && clock_ok && buttons_ok,
          "depois de %.1f s com o botao verde=%d, [N] devolve os objetos=%d, zera o tempo da fase (%.1f s) e mantem as anteriores (%.0f s)=%d, botoes soltos=%d",
          before, (int)was_active, (int)reset_scene, L.elapsed, L.carried,
          (int)clock_ok, (int)buttons_ok);
}

int main()
{
    printf("== M9: duas fases, plato e dois botoes (passo fixo de %.4f s)\n\n", FS);

    CaseA();
    CaseB();
    CaseC();
    CaseD();
    CaseE();
    CaseF();

    printf("\n== t_m9: %d verificacao(oes) FALHOU/FALHARAM\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
