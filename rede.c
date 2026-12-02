#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "rede.h"

bool rede_enviar_jogador(Client *c, const char *nome, int cor){
    char msg[256];
    snprintf(msg, sizeof msg, "N %d %s\n", cor, nome);
    return Client_sendLine(c, msg) >= 0;
}
bool rede_receber_jogador(Client *c, char *nome, int *cor){
    char msg[256];
    if(Client_receiveLine(c, msg) < 0 || sscanf(msg, "N %d %12s", cor, nome) != 2) return false;
    for(int i=0; nome[i]; i++) if(!isalnum((unsigned char)nome[i])) return false;
    return *cor==9 || *cor==11 || *cor==13 || *cor==14 || *cor==15 || *cor==208;
}
bool rede_enviar_comando(Client *c, Comando cmd, bool sair){
    char msg[256];
    snprintf(msg, sizeof msg, "C %d %d %d %d\n", cmd.dl, cmd.dc, cmd.atira, sair);
    return Client_sendLine(c, msg) >= 0;
}
bool rede_receber_comando(Client *c, Comando *cmd, bool *sair){
    char msg[256]; int tiro, fim;
    if(Client_receiveLine(c,msg)<0 || sscanf(msg,"C %d %d %d %d", &cmd->dl,&cmd->dc,&tiro,&fim)!=4) return false;
    cmd->atira = tiro != 0; *sair = fim != 0;
    return true;
}
/* Envia somente os dados visiveis, em texto, sem copiar structs pela rede. */
bool rede_enviar_estado(Client *c, const Estado *e, bool salvou){
    char msg[256];
    const Jogador *a=&e->j[0], *b=&e->j[1];
    snprintf(msg,sizeof msg,"S %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
        e->vencedor,salvou,a->l,a->c,a->vida,a->ammo,a->point,e->destaque[0],
        b->l,b->c,b->vida,b->ammo,b->point,e->destaque[1],
        e->m.ativo,e->m.l,e->m.c,e->v.ativo,e->v.l,e->v.c,e->v.valor);
    strcat(msg," T");
    for(int i=0;i<MAX_TIROS;i++){
        char par[16];
        snprintf(par,sizeof par," %d %d",e->t[i].ativo?e->t[i].l:0,e->t[i].ativo?e->t[i].c:0);
        if(strlen(msg)+strlen(par)+1>=sizeof msg) return false;
        strcat(msg,par);
    }
    strcat(msg,"\n");
    return Client_sendLine(c,msg)>=0;
}
bool rede_receber_estado(Client *c, Estado *e, bool *salvou){
    char msg[256]; int s,m,v,d0,d1;
    Jogador *a=&e->j[0], *b=&e->j[1];
    if(Client_receiveLine(c,msg)<0 || sscanf(msg,"S %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
        &e->vencedor,&s,&a->l,&a->c,&a->vida,&a->ammo,&a->point,&d0,
        &b->l,&b->c,&b->vida,&b->ammo,&b->point,&d1,
        &m,&e->m.l,&e->m.c,&v,&e->v.l,&e->v.c,&e->v.valor)!=21) return false;
    *salvou=s!=0; e->m.ativo=m!=0; e->v.ativo=v!=0;
    e->destaque[0]=d0; e->destaque[1]=d1;
    char *p=strchr(msg,'T');
    if(!p) return false;
    p++;
    for(int i=0;i<MAX_TIROS;i++){
        int n;
        if(sscanf(p," %d %d%n",&e->t[i].l,&e->t[i].c,&n)!=2) return false;
        e->t[i].ativo=e->t[i].l!=0; p+=n;
    }
    return true;
}
