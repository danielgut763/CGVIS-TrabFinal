#ifndef LEVEL_H
#define LEVEL_H

// Logica da fase (M6, estendida no M9 para duas fases): botoes, porta da
// saida elevada, condicao de vitoria e cronometro.
//
// Fluxo do puzzle, como descrito nas limitacoes do SPEC.md:
//   1. Um objeto pegavel grande o suficiente (altura >= min_height do botao)
//      apoiado sobre ele o deixa verde. Com TODOS os botoes da fase verdes ao
//      mesmo tempo, a porta abre.
//   2. A saida fica a 2,2 m do chao, fora do alcance do pulo, entao e preciso
//      subir em algum objeto aumentado (na fase 2, no plato).
//   3. Chegar ao fundo do corredor do lado de fora conclui a fase. Depois da
//      ultima fase, o jogo termina e o tempo TOTAL e mostrado.
//
// Os testes de "esta em cima do botao" e de "a porta pode fechar" sao
// sobreposicao de AABBs (collisions.cpp).

#include <vector>

#include "collisions.h"
#include "scene.h"

namespace LevelConfig
{
    const float KILL_Y = -5.0f; // abaixo disto um objeto ou o jogador voltou ao inicio
}

// Estado de um botao da fase (um na fase 1, dois na fase 2).
struct ButtonState
{
    float press;   // animacao da placa, 0 = solta, 1 = no fundo
    bool  pressed; // ha algo sobre ela
    bool  active;  // e esse algo e alto o bastante
};

struct LevelState
{
    std::vector<Instance> initial; // copia da cena inicial, para reiniciar e
                                   // devolver objetos que cairam para fora

    int   phase;                   // fase construida (Phase::ONE ou Phase::TWO)

    glm::vec3 door_closed_pos;     // posicao da porta fechada
    float door_offset;             // quanto a porta ja desceu (0 = fechada)

    std::vector<ButtonState> buttons; // na ordem de g_Buttons
    bool  all_active;              // todos os botoes ativos: a porta abre

    bool  won;                     // fase atual concluida
    float elapsed;                 // tempo na fase atual, em segundos
    float win_time;                // elapsed no instante em que a fase foi vencida

    // Cronometro do jogo inteiro: soma dos tempos das fases ja concluidas.
    // Na fase 2 vale o tempo da fase 1, entao o total e carried + win_time.
    float carried;
    bool  game_won;                // a ultima fase foi concluida
};

// Guarda o estado inicial da cena e zera a logica. Chamar logo depois de
// BuildScene, com a mesma fase que foi construida e com o tempo somado das
// fases anteriores ("carried"; 0 na primeira).
void LevelInit(LevelState& L, int phase = Phase::ONE, float carried = 0.0f);

// Volta a cena ao estado inicial (tecla N): mesma fase, tempo da fase zerado,
// tempo das fases anteriores preservado.
void LevelRestart(LevelState& L);

// Tempo total de jogo ate agora: fases anteriores + fase atual.
float LevelTotalTime(const LevelState& L);

// Avanca a logica da fase por um passo "dt".
//   held_instance: objeto na mao do jogador (-1 se nenhum); nao conta como
//                  apoiado no botao enquanto esta sendo carregado.
void LevelUpdate(LevelState& L, int held_instance, const AABB& player_box, float dt);

// Verdadeiro se o jogador esta no corredor da saida.
bool LevelPlayerAtExit(const AABB& player_box);

#endif // LEVEL_H
