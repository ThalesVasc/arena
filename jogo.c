#include <stdlib.h>
#include "jogo.h"
#define ESPERA_MIN 60
#define ESPERA_MAX 150

#define VIDA_INICIAL 3
#define TIRO_TICKS   2          /* o tiro anda 1 casa a cada 2 frames */

#define VIDA_MAX        10      /* limite de vida de cada jogador */
#define CURA_MAX_VALOR  3       /* aparecem "V+1" ate "V+3" */
#define CURA_LARGURA    3       /* "V+n" ocupa 3 colunas na tela */
#define ESPERA_CURA_MIN 200
#define ESPERA_CURA_MAX 400

#define PULSO_QUADROS 10        /* quanto tempo um destaque do HUD dura (10 x 0,03 s) */

static int sortear(int minimo, int maximo){
    return minimo + rand() % (maximo - minimo + 1);
}

static bool dentro(const Estado *e, int l, int c){
    return l >= e->arena.min_l && l <= e->arena.max_l &&
           c >= e->arena.min_c && c <= e->arena.max_c;
}

/* Faz o HUD destacar o jogador i por alguns quadros (dano, cura ou municao). */
static void sinalizar(Estado *e, int i, Destaque tipo){
    e->destaque[i] = tipo;
    e->pulso[i] = PULSO_QUADROS;
}

static void atualizar_pulsos(Estado *e){
    for(int i = 0; i < 2; i++)
        if(e->pulso[i] > 0 && --e->pulso[i] == 0) e->destaque[i] = DESTAQUE_NENHUM;
}

/* Registra uma regiao da tela que deixou de ser ocupada (a logica nao desenha). */
static void marcar_apagar(Estado *e, int l, int c, int largura){
    if(e->n_apagar >= MAX_APAGAR) return;
    e->apagar[e->n_apagar][0] = l;
    e->apagar[e->n_apagar][1] = c;
    e->apagar[e->n_apagar][2] = largura;
    e->n_apagar++;
}

/* pontos[] vem de fora para o placar sobreviver entre as partidas */
void jogo_iniciar(Estado *e, const int pontos[2], const int cores[2]){
    int meio = (e->arena.min_l + e->arena.max_l) / 2;
    e->j[0] = (Jogador){ .l = meio, .c = e->arena.min_c + 2, .dl = 0, .dc = 1,
                         .ammo = 0, .point = pontos[0], .vida = VIDA_INICIAL,
                         .cor = cores[0] };
    e->j[1] = (Jogador){ .l = meio, .c = e->arena.max_c - 2, .dl = 0, .dc = -1,
                         .ammo = 0, .point = pontos[1], .vida = VIDA_INICIAL,
                         .cor = cores[1] };
    e->m.ativo = false;
    e->m.espera = sortear(ESPERA_MIN, ESPERA_MAX);
    e->v.ativo = false;
    e->v.espera = sortear(ESPERA_CURA_MIN, ESPERA_CURA_MAX);
    for(int i = 0; i < MAX_TIROS; i++) e->t[i].ativo = false;
    e->vencedor = -1;
    e->n_apagar = 0;
    e->tick = 0;
    for(int i = 0; i < 2; i++){ e->destaque[i] = DESTAQUE_NENHUM; e->pulso[i] = 0; }
}

static bool mover(Estado *e, int i, int dl, int dc){
    int nl = e->j[i].l + dl, nc = e->j[i].c + dc;
    int outro = 1 - i;

    if (!dentro(e, nl, nc)) return false;
    if (nl == e->j[outro].l && nc == e->j[outro].c) return false;  /* ocupado */

    marcar_apagar(e, e->j[i].l, e->j[i].c, 1);      /* a casa antiga fica vazia */
    e->j[i].l = nl;
    e->j[i].c = nc;
    return true;
}

/* a casa (l, c) esta coberta pelo texto "V+n" da cura? */
static bool cura_ocupa(const Estado *e, int l, int c){
    return e->v.ativo && l == e->v.l && c >= e->v.c && c < e->v.c + CURA_LARGURA;
}

static void gerar_item(Estado *e){
    int l, c;
    do{
        l = sortear(e->arena.min_l, e->arena.max_l);
        c = sortear(e->arena.min_c, e->arena.max_c);
    } while((l == e->j[0].l && c == e->j[0].c) ||
            (l == e->j[1].l && c == e->j[1].c) ||
            cura_ocupa(e, l, c));

    e->m.l = l;
    e->m.c = c;
    e->m.ativo = true;
}

static void atualizar_item(Estado *e){
    if(!e->m.ativo){
        if(--e->m.espera <= 0) gerar_item(e);
        return;
    }
    for(int i = 0; i < 2; i++){
        if(e->j[i].l == e->m.l && e->j[i].c == e->m.c){
            e->j[i].ammo++;
            sinalizar(e, i, DESTAQUE_MUNICAO);
            e->m.ativo = false;
            e->m.espera = sortear(ESPERA_MIN, ESPERA_MAX);
            break;
        }
    }
}

/* Sorteia uma posicao em que as 3 colunas de "V+n" cabem na arena e ficam livres. */
static void gerar_cura(Estado *e){
    int l, c;
    bool livre;
    do{
        l = sortear(e->arena.min_l, e->arena.max_l);
        c = sortear(e->arena.min_c, e->arena.max_c - CURA_LARGURA + 1);

        livre = true;
        for(int k = 0; k < CURA_LARGURA; k++){
            for(int i = 0; i < 2; i++)
                if(e->j[i].l == l && e->j[i].c == c + k) livre = false;
            if(e->m.ativo && e->m.l == l && e->m.c == c + k) livre = false;
        }
    } while(!livre);

    e->v.l = l;
    e->v.c = c;
    e->v.valor = sortear(1, CURA_MAX_VALOR);
    e->v.ativo = true;
}

/* Quem encostar em qualquer coluna do "V+n" recupera exatamente n de vida (maximo VIDA_MAX). */
static void atualizar_cura(Estado *e){
    if(!e->v.ativo){
        if(--e->v.espera <= 0) gerar_cura(e);
        return;
    }
    for(int i = 0; i < 2; i++){
        if(cura_ocupa(e, e->j[i].l, e->j[i].c)){
            e->j[i].vida += e->v.valor;
            if(e->j[i].vida > VIDA_MAX) e->j[i].vida = VIDA_MAX;
            sinalizar(e, i, DESTAQUE_CURA);

            marcar_apagar(e, e->v.l, e->v.c, CURA_LARGURA);   /* some o texto "V+n" */
            e->v.ativo = false;
            e->v.espera = sortear(ESPERA_CURA_MIN, ESPERA_CURA_MAX);
            break;
        }
    }
}

/* ---------------------------------------------------------- combate */

/* Gasta 1 de municao e cria um tiro na direcao em que o jogador olha. */
static void disparar(Estado *e, int i){
    Jogador *p = &e->j[i];

    if(p->ammo <= 0) return;
    if(!dentro(e, p->l + p->dl, p->c + p->dc)) return;   /* parede colada: nao gasta municao */

    for(int k = 0; k < MAX_TIROS; k++){
        if(!e->t[k].ativo){
            e->t[k] = (Tiro){ .l = p->l, .c = p->c, .dl = p->dl, .dc = p->dc,
                              .dono = i, .ativo = true };
            p->ammo--;
            return;
        }
    }
}

/* Anda 1 casa com cada tiro; remove ao sair da arena ou acertar o oponente. */
static void atualizar_tiros(Estado *e){
    for(int k = 0; k < MAX_TIROS; k++){
        Tiro *t = &e->t[k];
        if(!t->ativo) continue;

        Jogador *alvo = &e->j[1 - t->dono];

        marcar_apagar(e, t->l, t->c, 1);            /* posicao antiga fica vazia */

        int nl = t->l + t->dl, nc = t->c + t->dc;
        if((alvo->l == t->l && alvo->c == t->c) ||
           (alvo->l == nl && alvo->c == nc)){
            alvo->vida--;
            sinalizar(e, 1 - t->dono, DESTAQUE_DANO);
            t->ativo = false;
        }else if(!dentro(e, nl, nc)){
            t->ativo = false;
        }else{
            t->l = nl;
            t->c = nc;
        }
    }
}

static void verificar_fim(Estado *e){
    for(int i = 0; i < 2; i++)
        if(e->j[i].vida < 0) e->j[i].vida = 0;

    bool m0 = e->j[0].vida == 0, m1 = e->j[1].vida == 0;
    if(m0 && m1) e->vencedor = 2;
    else if(m1)  e->vencedor = 0;
    else if(m0)  e->vencedor = 1;
}

/* Um quadro de simulacao: recebe comandos, sem ler teclado ou desenhar. */
void jogo_atualizar(Estado *e, const Comando comandos[2]){
    if(e->vencedor != -1) return;
    for(int i = 0; i < 2; i++){
        Comando cmd = comandos[i];
        if((cmd.dl == 0 && (cmd.dc == -1 || cmd.dc == 1)) ||
           (cmd.dc == 0 && (cmd.dl == -1 || cmd.dl == 1))){
            e->j[i].dl = cmd.dl;
            e->j[i].dc = cmd.dc;
            mover(e, i, cmd.dl, cmd.dc);
        }
        if(cmd.atira) disparar(e, i);
    }
    atualizar_item(e);
    atualizar_cura(e);
    if(++e->tick % TIRO_TICKS == 0) atualizar_tiros(e);
    verificar_fim(e);
    atualizar_pulsos(e);
}

void jogo_pontuar(Estado *e){
    int v = e->vencedor;
    if(v == 0 || v == 1){
        e->j[v].point++;
        e->j[1-v].point--;
    }
}
void jogo_dados(const Estado *e, int ammo[2], int vida[2], int pontos[2]){
    for(int i = 0; i < 2; i++){
        ammo[i]   = e->j[i].ammo;
        vida[i]   = e->j[i].vida;
        pontos[i] = e->j[i].point;
    }
}

