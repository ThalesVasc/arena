#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "jogo.h"
#include "persistencia.h"
#include "rede.h"
#include <string.h>

static void desenhar_hud(Estado *e){
    int ammo[2], vida[2], pontos[2];
    jogo_dados(e, ammo, vida, pontos);
    int cores[2] = { e->j[0].cor, e->j[1].cor };
    interface_desenhar_hud(&e->arena, e->nome, ammo, vida, pontos, cores, e->destaque);
}

/* Traduz o estado para chamadas da interface: apaga o que saiu, depois desenha. */
static void desenhar_cena(Estado *e){
    for(int i = 0; i < e->n_apagar; i++)
        interface_apagar(e->apagar[i][0], e->apagar[i][1], e->apagar[i][2]);
    e->n_apagar = 0;

    if(e->m.ativo) interface_desenhar_item(e->m.l, e->m.c);
    if(e->v.ativo) interface_desenhar_cura(e->v.l, e->v.c, e->v.valor);

    for(int k = 0; k < MAX_TIROS; k++)
        if(e->t[k].ativo) interface_desenhar_tiro(e->t[k].l, e->t[k].c);

    for(int i = 0; i < 2; i++)
        interface_desenhar_jogador(e->j[i].l, e->j[i].c, e->j[i].cor);

    desenhar_hud(e);
}

/* O modo local fornece os comandos; futuramente o host podera receber
 * o comando do segundo jogador pela rede, sem mudar jogo_atualizar. */
static void jogar(const int cores[2], char nomes[2][INTERFACE_NOME_MAX + 1]){
    Estado e = {0};
    int pontos[2] = {0, 0}, ammo[2], vida[2];
    for(int i = 0; i < 2; i++)
        snprintf(e.nome[i], sizeof e.nome[i], "%s", nomes[i]);
    interface_carregar_pontos(pontos);

    do{
        if(!interface_preparar_arena(&e.arena)) return;
        jogo_iniciar(&e, pontos, cores);
        interface_desenhar_arena(&e.arena);
        while(e.vencedor == -1){
            Entrada in = interface_ler_entrada();
            if(in.sair) return;
            jogo_atualizar(&e, in.jogador);
            desenhar_cena(&e);
            if(e.vencedor == -1) interface_pausar(QUADRO_SEG);
        }
        jogo_pontuar(&e);
        jogo_dados(&e, ammo, vida, pontos);
        bool salvou = interface_salvar_partida(e.vencedor, vida, ammo, pontos);
        desenhar_hud(&e);
        interface_mostrar_resultado(&e.arena, e.vencedor, salvou, e.nome);
    }while(interface_confirmar_revanche());
}

/* Arena comum aos dois terminais; o servidor e o unico que simula. */
static void apagar_cena(const Estado *e){
    for(int i=0;i<2;i++) interface_apagar(e->j[i].l,e->j[i].c,1);
    if(e->m.ativo) interface_apagar(e->m.l,e->m.c,1);
    if(e->v.ativo) interface_apagar(e->v.l,e->v.c,3);
    for(int i=0;i<MAX_TIROS;i++) if(e->t[i].ativo) interface_apagar(e->t[i].l,e->t[i].c,1);
}
static bool partida_rede(Client *c, bool host, Estado *e, int cores[2]){
    int pontos[2]={0}, ammo[2], vida[2];
    if(host) interface_carregar_pontos(pontos);
    for(;;){
        bool salvou=false, sair=false;
        Comando remoto={0};
        if(host){
            jogo_iniciar(e,pontos,cores);
            if(!rede_enviar_estado(c,e,false)) return false;
        }else if(!rede_receber_estado(c,e,&salvou)) return false;
        interface_desenhar_arena(&e->arena);
        desenhar_cena(e);
        while(e->vencedor==-1){
            Entrada in=interface_ler_entrada();
            if(host){
                if(in.sair) return true;
                if(!rede_receber_comando(c,&remoto,&sair)) return false;
                if(sair) return true;
                Comando cmds[2]={in.jogador[0],remoto};
                jogo_atualizar(e,cmds);
                if(e->vencedor!=-1){
                    jogo_pontuar(e); jogo_dados(e,ammo,vida,pontos);
                    salvou=interface_salvar_partida(e->vencedor,vida,ammo,pontos);
                }
                if(!rede_enviar_estado(c,e,salvou)) return false;
            }else{
                if(!rede_enviar_comando(c,in.jogador[0],in.sair)) return false;
                if(in.sair) return true;
                Estado novo=*e;
                if(!rede_receber_estado(c,&novo,&salvou)) return false;
                apagar_cena(e); *e=novo;
            }
            desenhar_cena(e);
            if(host && e->vencedor==-1) interface_pausar(QUADRO_SEG);
        }
        interface_mostrar_resultado(&e->arena,e->vencedor,salvou,e->nome);
        bool novamente=interface_confirmar_revanche();
        if(!rede_enviar_comando(c,(Comando){0},!novamente)) return false;
        if(!novamente) return true;
        if(!rede_receber_comando(c,&remoto,&sair)) return false;
        if(sair) return true;
    }
}
static void jogar_rede(bool host){
    Estado e={0}; int cores[2]; Arena local;
    if(!interface_preparar_arena(&local)) return;
    interface_definir_arena(&e.arena,ARENA_MIN_LARGURA,ARENA_MIN_ALTURA);
    Server *servidor=NULL; Client *c=NULL;
    bool ok=false;
    if(host){
        if(!interface_personagem_rede(e.nome[0],&cores[0],-1)) return;
        servidor=Server_create(PORTA);
        if(!servidor){ interface_erro_rede("Nao foi possivel abrir a porta 5000"); return; }
        interface_aviso("Servidor pronto - porta 5000","Informe seu IP ao colega | ESC cancela");
        while(!(c=Server_acceptNonBlocking(servidor))){
            if(interface_cancelou()){ Server_close(servidor); return; }
            interface_pausar(0.05f);
        }
        interface_aviso("Conectado","Aguardando escolha do jogador 2");
        ok=rede_enviar_jogador(c,e.nome[0],cores[0]) && rede_receber_jogador(c,e.nome[1],&cores[1]);
    }else{
        char ip[16];
        if(!interface_campo("Digite o IPv4 do servidor",ip,15,true)) return;
        interface_aviso("Conectando...","Aguarde");
        c=Client_connect(ip,PORTA);
        if(!c){ interface_erro_rede("Falha na conexao: confira IP e firewall"); return; }
        ok=rede_receber_jogador(c,e.nome[0],&cores[0]);
        if(ok && !interface_personagem_rede(e.nome[1],&cores[1],cores[0])){ Client_free(c); return; }
        if(ok) ok=rede_enviar_jogador(c,e.nome[1],cores[1]);
    }
    if(ok){
        e.j[0].cor=cores[0]; e.j[1].cor=cores[1];
        ok=partida_rede(c,host,&e,cores);
    }
    if(host) Server_close(servidor); else Client_free(c);
    if(!ok) interface_erro_rede("Conexao encerrada ou mensagem invalida");
}

int main(void){
    bool sair = false;
    int cores[2];
    char nomes[2][INTERFACE_NOME_MAX + 1];

    srand((unsigned)time(NULL));
    interface_iniciar();

    while(!sair){
        switch(interface_menu()){
            case 0: jogar_rede(true); break;
            case 1: jogar_rede(false); break;
            case 2:
                if(interface_escolher_jogadores(cores, nomes)) jogar(cores, nomes);
                break;
            case 3:  interface_mostrar_placar(); break;
            default: sair = true;                break;
        }
    }

    interface_finalizar();
    return 0;
}