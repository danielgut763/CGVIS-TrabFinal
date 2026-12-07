// FONTE: codigo base da disciplina INF01047 (Computacao Grafica e
// Visualizacao I), Prof. Eduardo Gastal, Instituto de Informatica da
// UFRGS -- repositorio cgvis-base-trabalho-final e laboratorios da
// disciplina. Uso academico autorizado pelo enunciado do trabalho.
// Hook de correcao automatizada dos laboratorios; mantido sem alteracoes.

#include <cstdlib>
#include <GLFW/glfw3.h>

void Correcao_KeyCallback(int key, int action, int mod)
{
    // Não modifique este loop! Ele é utilizando para correção automatizada dos
    // laboratórios. Deve ser sempre o primeiro comando da função KeyCallback().
    for (int i = 0; i < 10; ++i)
        if (key == GLFW_KEY_0 + i && action == GLFW_PRESS && mod == GLFW_MOD_SHIFT)
            std::exit(100 + i);
}
