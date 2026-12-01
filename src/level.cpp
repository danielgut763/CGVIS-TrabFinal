#include "level.h"

#include <algorithm>

#include "grab.h"   // GetMeshLocalBBox

// Caixa de colisao em mundo da instancia "idx", a partir da bbox local da
// malha. Passa por InstanceCollisionBox (scene.cpp), a mesma caixa da fisica:
// com objetos tombados (M8), a caixa dos 8 cantos de um peao deitado e mais
// alta que ele, e o botao poderia contar como "pesado" um objeto que na
// fisica tem outra altura.
static bool InstanceAABB(const Instance& inst, int idx, AABB* out)
{
    glm::vec3 lmin, lmax;
    if (!GetMeshLocalBBox(inst.mesh, &lmin, &lmax))
        return false;

    *out = InstanceCollisionBox(inst, idx, lmin, lmax);
    return true;
}

void LevelInit(LevelState& L, int phase, float carried)
{
    L.initial = g_Instances;
    L.phase   = phase;

    L.door_closed_pos = glm::vec3(0.0f);
    if (g_DoorInstance >= 0 && g_DoorInstance < (int)g_Instances.size())
        L.door_closed_pos = g_Instances[g_DoorInstance].pos;

    L.door_offset = 0.0f;

    // Um estado por botao da fase, na ordem de g_Buttons.
    ButtonState zero;
    zero.press   = 0.0f;
    zero.pressed = false;
    zero.active  = false;
    L.buttons.assign(g_Buttons.size(), zero);

    L.all_active = false;
    L.won        = false;
    L.elapsed    = 0.0f;
    L.win_time   = 0.0f;
    L.carried    = carried;
    L.game_won   = false;
}

void LevelRestart(LevelState& L)
{
    std::vector<Instance> initial = L.initial;
    int   phase   = L.phase;
    float carried = L.carried;

    g_Instances = initial;
    LevelInit(L, phase, carried);
}

float LevelTotalTime(const LevelState& L)
{
    return L.carried + (L.won ? L.win_time : L.elapsed);
}

bool LevelPlayerAtExit(const AABB& player_box)
{
    // Pes no nivel da plataforma e o centro ja passou da parede, dentro do
    // corredor.
    float cx = 0.5f * (player_box.min.x + player_box.max.x);

    return player_box.min.y >= Room::EXIT_Y0 - 0.2f
        && cx > Room::HALF_X + Room::THICKNESS + 0.3f;
}

void LevelUpdate(LevelState& L, int held_instance, const AABB& player_box, float dt)
{
    if (dt <= 0.0f)
        return;

    if (!L.won)
        L.elapsed += dt;

    // -----------------------------------------------------------------------
    // 1) Objetos que cairam para fora da sala (pela saida, por exemplo) voltam
    //    para o lugar de origem, para o puzzle nunca ficar sem solucao.
    // -----------------------------------------------------------------------
    for (size_t i = 0; i < g_Instances.size() && i < L.initial.size(); ++i)
    {
        Instance& inst = g_Instances[i];
        if (!inst.grabbable || (int)i == held_instance)
            continue;

        if (inst.pos.y < LevelConfig::KILL_Y)
            inst = L.initial[i];
    }

    // -----------------------------------------------------------------------
    // 2) Botoes: sobreposicao entre a AABB de cada objeto e um volume fino
    //    logo acima de cada placa. A porta so abre com TODOS ativos.
    // -----------------------------------------------------------------------
    if (L.buttons.size() != g_Buttons.size())
    {
        ButtonState zero;
        zero.press   = 0.0f;
        zero.pressed = false;
        zero.active  = false;
        L.buttons.resize(g_Buttons.size(), zero);
    }

    L.all_active = !g_Buttons.empty();

    for (size_t k = 0; k < g_Buttons.size(); ++k)
    {
        const ButtonSpec& spec = g_Buttons[k];
        ButtonState&      st   = L.buttons[k];

        AABB zone;
        zone.min = glm::vec3(spec.center.x - 0.5f*spec.size,
                             -0.02f,
                             spec.center.z - 0.5f*spec.size);
        zone.max = glm::vec3(spec.center.x + 0.5f*spec.size,
                             Puzzle::BUTTON_UP_H + 0.03f,
                             spec.center.z + 0.5f*spec.size);

        st.pressed = false;
        st.active  = false;

        for (size_t i = 0; i < g_Instances.size(); ++i)
        {
            const Instance& inst = g_Instances[i];
            if (!inst.grabbable || (int)i == held_instance)
                continue;

            AABB box;
            if (!InstanceAABB(inst, (int)i, &box) || !AABBOverlap(box, zone))
                continue;

            st.pressed = true;

            // "Peso" do objeto: a altura dele. Como a escala e uniforme, a
            // altura cresce junto com o volume, e so um objeto aumentado pela
            // mecanica passa do limite. Onde ha plato (spec.clearance > 0), a
            // propria colisao com ele ja limita a altura por cima: o objeto
            // tem de caber na folga, e por isso o encaixe e tao apertado.
            if (box.max.y - box.min.y >= spec.min_height)
                st.active = true;
        }

        // O jogador afunda a placa, mas e leve demais para abrir a porta.
        if (AABBOverlap(player_box, zone))
            st.pressed = true;

        if (!st.active)
            L.all_active = false;

        // Animacao da placa descendo e subindo, por dt.
        {
            float target = st.pressed ? 1.0f : 0.0f;
            float step   = 8.0f * dt;
            if (st.press < target) st.press = std::min(target, st.press + step);
            else                   st.press = std::max(target, st.press - step);
        }

        if (spec.instance >= 0 && spec.instance < (int)g_Instances.size())
        {
            Instance& b = g_Instances[spec.instance];
            float h = Puzzle::BUTTON_UP_H
                    + (Puzzle::BUTTON_DOWN_H - Puzzle::BUTTON_UP_H) * st.press;

            b.scale.y = h;
            b.pos.y   = 0.5f * h;

            if (st.active)       b.mat.pattern = PATTERN_BUTTON_ACTIVE;
            else if (st.pressed) b.mat.pattern = PATTERN_BUTTON_LIGHT;
            else                 b.mat.pattern = PATTERN_BUTTON_IDLE;
        }
    }

    // -----------------------------------------------------------------------
    // 3) Porta: desce enquanto os botoes estao ativos e sobe quando um deles
    //    e solto.
    //    Antes de subir, testa se a nova posicao encostaria no jogador ou em
    //    algum objeto: se sim, ela espera, para nunca prender nada dentro.
    // -----------------------------------------------------------------------
    if (g_DoorInstance >= 0 && g_DoorInstance < (int)g_Instances.size())
    {
        Instance& door = g_Instances[g_DoorInstance];

        float target = L.all_active ? Puzzle::DOOR_TRAVEL : 0.0f;
        float step   = Puzzle::DOOR_SPEED * dt;

        if (L.door_offset < target)
        {
            L.door_offset = std::min(target, L.door_offset + step);
        }
        else if (L.door_offset > target)
        {
            float next = std::max(target, L.door_offset - step);

            Instance probe = door;
            probe.pos      = L.door_closed_pos - glm::vec3(0.0f, next, 0.0f);

            AABB door_box;
            bool blocked = false;

            glm::vec3 lmin, lmax;
            if (GetMeshLocalBBox(probe.mesh, &lmin, &lmax))
            {
                // A porta colide com a espessura inteira da parede; quem sabe
                // disso e InstanceCollisionBox (scene.cpp).
                door_box = InstanceCollisionBox(probe, g_DoorInstance, lmin, lmax);

                if (AABBOverlap(door_box, player_box))
                    blocked = true;

                for (size_t i = 0; i < g_Instances.size() && !blocked; ++i)
                {
                    const Instance& o = g_Instances[i];
                    if (!o.grabbable)
                        continue;

                    AABB ob;
                    if (InstanceAABB(o, (int)i, &ob) && AABBOverlap(door_box, ob))
                        blocked = true;
                }
            }

            if (!blocked)
                L.door_offset = next;
        }

        door.pos = L.door_closed_pos - glm::vec3(0.0f, L.door_offset, 0.0f);
    }

    // -----------------------------------------------------------------------
    // 4) Vitoria.
    // -----------------------------------------------------------------------
    if (!L.won && LevelPlayerAtExit(player_box))
    {
        L.won      = true;
        L.win_time = L.elapsed;

        // Na ultima fase, vencer encerra o jogo; quem troca de fase e main.cpp
        // (precisa reconstruir a cena, as luzes e os cube maps de sombra).
        if (L.phase >= Phase::COUNT - 1)
            L.game_won = true;
    }
}
