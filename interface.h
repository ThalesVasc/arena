
#ifndef INTERFACE_H
#define INTERFACE_H

#include <stdbool.h>

#define INTERFACE_NOME_MAX      12             /* maximo de letras do nome (sem o '\0') */
#define INTERFACE_NUM_JOGADORES 2

/** Tamanho minimo da moldura da arena (o HUD do topo precisa dessa largura). */
#define ARENA_MIN_LARGURA 76
#define ARENA_MIN_ALTURA  20

typedef struct {
    int largura, altura;           /* tamanho total da moldura */
    int min_l, max_l;              /* area util (dentro da moldura, abaixo do HUD) */
    int min_c, max_c;
} Arena;

/** Destaques temporarios do HUD, disparados por eventos da partida. */
typedef enum {
    DESTAQUE_NENHUM = 0,
    DESTAQUE_DANO,                 /* texto da vida fica vermelho */
    DESTAQUE_CURA,                 /* texto da vida fica verde */
    DESTAQUE_MUNICAO               /* contador de municao fica verde */
} Destaque;

bool interface_preparar_arena(Arena *a);

void interface_definir_arena(Arena *a, int largura, int altura);

/** O que um jogador pediu neste quadro. dl/dc = 0 significa "nao moveu". */
typedef struct {
    int  dl;        /* -1 sobe, +1 desce  */
    int  dc;        /* -1 esquerda, +1 direita */
    bool atira;
} Comando;

/** Tudo que foi digitado desde o ultimo quadro. */
typedef struct {
    Comando jogador[INTERFACE_NUM_JOGADORES];
    bool    sair;   /* ESC */
} Entrada;

Entrada interface_ler_entrada(void);

bool interface_confirmar_revanche(void);

/** Prepara o terminal para o jogo (esconde o cursor). Chame uma vez no inicio. */
void interface_iniciar(void);

/** Restaura o terminal (limpa a tela, mostra o cursor). Chame antes de sair. */
void interface_finalizar(void);

/** Pausa entre quadros, em segundos (ex: 0.03f). */
void interface_pausar(float segundos);

/** Limpa a tela e desenha a moldura da arena com a barra do HUD no topo. */
void interface_desenhar_arena(const Arena *a);

/** Apaga 'largura' colunas a partir de (linha, coluna). */
void interface_apagar(int linha, int coluna, int largura);

/** Jogador = bloco de 1 casa na cor (enum Color) escolhida na skin. */
void interface_desenhar_jogador(int linha, int coluna, int cor);

/** Item de municao ("M"). */
void interface_desenhar_item(int linha, int coluna);

/** Item de cura ("V+valor"); ocupa 3 colunas a partir de 'coluna'. */
void interface_desenhar_cura(int linha, int coluna, int valor);

/** Tiro ("-"). */
void interface_desenhar_tiro(int linha, int coluna);

void interface_desenhar_hud(const Arena *a,
                            char nomes[INTERFACE_NUM_JOGADORES][INTERFACE_NOME_MAX + 1],
                            const int ammo[INTERFACE_NUM_JOGADORES],
                            const int vida[INTERFACE_NUM_JOGADORES],
                            const int pontos[INTERFACE_NUM_JOGADORES],
                            const int cores[INTERFACE_NUM_JOGADORES],
                            const Destaque destaque[INTERFACE_NUM_JOGADORES]);

/** Mensagem de fim de partida, centralizada na arena (vencedor/empate, se salvou, como continuar). */
void interface_mostrar_resultado(const Arena *a, int vencedor, bool salvou,
                                 char nomes[INTERFACE_NUM_JOGADORES][INTERFACE_NOME_MAX + 1]);

/** Menu: criar, conectar, local, placar, sair (0 a 4). */
int  interface_menu(void);

bool interface_escolher_jogadores(int cores[INTERFACE_NUM_JOGADORES],
                                  char nomes[INTERFACE_NUM_JOGADORES][INTERFACE_NOME_MAX + 1]);

/** Tela com o placar acumulado e os dados da ultima partida. */
void interface_mostrar_placar(void);

void interface_aviso(const char *texto, const char *detalhe);
void interface_erro_rede(const char *texto);
bool interface_cancelou(void);
bool interface_campo(const char *rotulo, char *texto, int max, bool ip);
bool interface_personagem_rede(char *nome, int *cor, int proibida);
#endif /* INTERFACE_H */
