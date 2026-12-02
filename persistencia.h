#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H
#include <stdbool.h>
#include "interface.h"
#define ARQUIVO_PARTIDA "ultima_partida.txt"
bool ler_partida(int d[7]);
bool interface_salvar_partida(int vencedor, const int vida[2], const int ammo[2], const int pontos[2]);
bool interface_carregar_pontos(int pontos[2]);
#endif
