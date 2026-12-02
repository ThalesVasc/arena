#include <stdio.h>
#include "persistencia.h"


/* Grava os dados da ultima partida. Retorna false se nao conseguiu gravar. */
bool interface_salvar_partida(int vencedor, const int vida[INTERFACE_NUM_JOGADORES],
                              const int ammo[INTERFACE_NUM_JOGADORES],
                              const int pontos[INTERFACE_NUM_JOGADORES]){
    FILE *f = fopen(ARQUIVO_PARTIDA, "w");
    if(f == NULL) return false;

    int num = (vencedor == 0 || vencedor == 1) ? vencedor + 1 : 0;  /* 0 = empate */

    int ok = fprintf(f,
        "vencedor=%d\n"
        "vida1=%d\nvida2=%d\n"
        "municao1=%d\nmunicao2=%d\n"
        "pontos1=%d\npontos2=%d\n",
        num, vida[0], vida[1], ammo[0], ammo[1], pontos[0], pontos[1]);

    if(fclose(f) != 0) return false;
    return ok > 0;
}


bool ler_partida(int d[7]){
    FILE *f = fopen(ARQUIVO_PARTIDA, "r");
    if(f == NULL) return false;

    int lidos = fscanf(f,
        " vencedor=%d vida1=%d vida2=%d municao1=%d municao2=%d pontos1=%d pontos2=%d",
        &d[0], &d[1], &d[2], &d[3], &d[4], &d[5], &d[6]);
    fclose(f);
    return lidos == 7;
}


bool interface_carregar_pontos(int pontos[INTERFACE_NUM_JOGADORES]){
    int d[7];
    if(!ler_partida(d)) return false;
    pontos[0] = d[5];
    pontos[1] = d[6];
    return true;
}

