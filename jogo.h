#ifndef JOGO_H
#define JOGO_H
#include "interface.h"
#define MAX_TIROS    16
#define MAX_APAGAR   40         
#define QUADRO_SEG   0.03f
typedef struct{
    int l;
    int c;
    int dl;                 
    int dc;
    int ammo;
    int point;
    int vida;
    int cor;                
}Jogador;

typedef struct{
    int l;
    int c;
    bool ativo;
    int espera;
}Item;

typedef struct{
    int l;
    int c;                  
    int valor;              
    bool ativo;
    int espera;
}Cura;

typedef struct{
    int l;
    int c;
    int dl;
    int dc;
    int dono;               
    bool ativo;
}Tiro;

typedef struct{
    Jogador j[INTERFACE_NUM_JOGADORES];
    char nome[INTERFACE_NUM_JOGADORES][INTERFACE_NOME_MAX + 1];   
    Item m;
    Cura v;
    Tiro t[MAX_TIROS];
    int vencedor;           

    Arena arena;            
    Destaque destaque[INTERFACE_NUM_JOGADORES];   
    int pulso[INTERFACE_NUM_JOGADORES];           

    int apagar[MAX_APAGAR][3];   
    int n_apagar;
    unsigned tick;
}Estado;

void jogo_iniciar(Estado *e, const int pontos[2], const int cores[2]);
void jogo_atualizar(Estado *e, const Comando comandos[2]);
void jogo_pontuar(Estado *e);
void jogo_dados(const Estado *e, int ammo[2], int vida[2], int pontos[2]);
#endif
