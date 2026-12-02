#ifndef REDE_H
#define REDE_H
#include "Cnet.h"
#include "jogo.h"
#define PORTA 5000
bool rede_enviar_comando(Client *c, Comando cmd, bool sair);
bool rede_receber_comando(Client *c, Comando *cmd, bool *sair);
bool rede_enviar_estado(Client *c, const Estado *e, bool salvou);
bool rede_receber_estado(Client *c, Estado *e, bool *salvou);
bool rede_enviar_jogador(Client *c, const char *nome, int cor);
bool rede_receber_jogador(Client *c, char *nome, int *cor);
#endif
