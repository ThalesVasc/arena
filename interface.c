
#include "Clic.h"
#include "interface.h"
#include <ctype.h>
#include "persistencia.h"
static void desenhar_texto(int linha, int coluna, Color cor, const char *texto){
    Clic_setFontColor(cor);
    Clic_move(linha, coluna);
    printf("%s", texto);
    Clic_resetColor();
    fflush(stdout);
}

static void moldura(int l, int c, int largura, int altura){
    Clic_clearScreen();
    Clic_setFontColor(Color_BLUE);
    Clic_move(l, c);
    Clic_printBox(largura, altura);
    Clic_resetColor();
}

static int largura_texto(const char *texto){
    int n = Clic_textWidth(texto);
    return n < 0 ? (int)strlen(texto) : n;
}

static void centralizar(int linha, int coluna, int largura, const char *texto){
    Clic_move(linha, coluna);
    printf("%*s", largura, "");
    int inicio = coluna + (largura - largura_texto(texto)) / 2;
    Clic_move(linha, inicio < coluna ? coluna : inicio);
    printf("%s", texto);
}

static void titulo(int linha, int largura, Color cor, const char *texto){
    Clic_setFontColor(cor);
    centralizar(linha, 2, largura - 2, texto);
    Clic_resetColor();
}

static int confirmar(void){
    int k;
    do { k = Clic_keyCapture(); } while(k != Key_ENTER && k != Key_ESC);
    return k;
}

void interface_iniciar(void){
    Clic_hideCursor();
}

void interface_finalizar(void){
    Clic_clearScreen();
    Clic_showCursor();
    Clic_fixDraw();
}

void interface_pausar(float segundos){
    Clic_pause(segundos);
}

Entrada interface_ler_entrada(void){
    Entrada in = {0};
    int teclas[2][4] = {{Key_UP, Key_DOWN, Key_LEFT, Key_RIGHT},
                        {Key_W, Key_S, Key_A, Key_D}};
    int dl[4] = {-1, 1, 0, 0}, dc[4] = {0, 0, -1, 1};
    int k;
    while((k = Clic_keyCaptureNonBlocking()) != EOF){
        for(int i = 0; i < 2; i++){
            for(int d = 0; d < 4; d++){
                if(k == teclas[i][d]){
                    in.jogador[i].dl = dl[d];
                    in.jogador[i].dc = dc[d];
                }
            }
        }
        if(k == Key_E) in.jogador[0].atira = true;
        if(k == Key_R) in.jogador[1].atira = true;
        if(k == Key_ESC) in.sair = true;
    }
    return in;
}

bool interface_confirmar_revanche(void){
    while(Clic_keyCaptureNonBlocking() != EOF) {}
    return confirmar() == Key_ENTER;
}
/* Linhas fixas da moldura: 1 borda, 2 HUD, 3 separador, 4 em diante = arena. */
#define LINHA_HUD        2
#define LINHA_SEPARADOR  3
#define LINHA_PRIMEIRA   4
void interface_definir_arena(Arena *a, int largura, int altura){
    a->largura = largura;
    a->altura  = altura;
    a->min_l   = LINHA_PRIMEIRA;
    a->max_l   = altura - 1;          /* a ultima linha da moldura e a borda inferior */
    a->min_c   = 2;
    a->max_c   = largura - 1;
}

bool interface_preparar_arena(Arena *a){
    for(;;){
        int largura = Clic_getScreenWidth();
        /* Clic_printBox nunca usa a ultima linha do terminal (evita rolagem) */
        int altura  = Clic_getScreenHeight() - 1;
        if(largura >= ARENA_MIN_LARGURA && altura >= ARENA_MIN_ALTURA){
            interface_definir_arena(a, largura, altura);
            return true;
        }
        Clic_clearScreen();
        Clic_setFontColor(Color_RED);
        Clic_move(1, 1);
        printf("Terminal pequeno: %d colunas x %d linhas.", largura, altura + 1);
        Clic_resetColor();
        Clic_move(2, 1);
        printf("Minimo necessario: %d x %d.", ARENA_MIN_LARGURA, ARENA_MIN_ALTURA + 1);
        Clic_move(4, 1);
        printf("Aumente a janela e aperte ENTER. ESC volta ao menu.");
        fflush(stdout);
        if(confirmar() == Key_ESC) return false;
    }
}

void interface_desenhar_arena(const Arena *a){
    moldura(1, 1, a->largura, a->altura);
    Clic_setFontColor(Color_BLUE);
    Clic_move(LINHA_SEPARADOR, 1);                  /* separa o HUD da area de jogo */
    Clic_printSymbol(Symbol_T_SIDE_L);
    Clic_printHLine(a->largura - 2);
    Clic_printSymbol(Symbol_T_SIDE_R);
    Clic_resetColor();
    fflush(stdout);
}

void interface_apagar(int linha, int coluna, int largura){
    Clic_move(linha, coluna);
    printf("%*s", largura, "");
    fflush(stdout);
}

void interface_desenhar_jogador(int linha, int coluna, int cor){
    Clic_setBackgroundColor((Color)cor);
    Clic_move(linha, coluna);
    printf(" ");
    Clic_resetColor();
    fflush(stdout);
}

void interface_desenhar_item(int linha, int coluna){
    desenhar_texto(linha, coluna, Color_GREEN, "M");
}

void interface_desenhar_cura(int linha, int coluna, int valor){
    char texto[16];
    snprintf(texto, sizeof texto, "V+%d", valor);
    desenhar_texto(linha, coluna, Color_MAGENTA, texto);
}

void interface_desenhar_tiro(int linha, int coluna){
    desenhar_texto(linha, coluna, Color_WHITE, "-");
}
/* Bloco de 2 casas na cor da skin do jogador. */
static void hud_bloco(int cor){
    Clic_setBackgroundColor((Color)cor);
    printf("  ");
    Clic_resetColor();
}

static void hud_lado(int coluna, bool bloco_primeiro, const char *nome, int cor,
                     int vida, int municao, Destaque destaque){
    Clic_move(LINHA_HUD, coluna);
    if(bloco_primeiro) { hud_bloco(cor); printf(" "); }
    Clic_setFontColor((Color)cor);
    printf("%-*s", INTERFACE_NOME_MAX, nome);
    Clic_resetColor();
    if(!bloco_primeiro) { printf(" "); hud_bloco(cor); }
    printf(" ");
    /* vida em texto: a cor reage aos eventos (dano = vermelho, cura = verde) */
    Color cor_vida = Color_WHITE;
    if(destaque == DESTAQUE_DANO) cor_vida = Color_RED;
    if(destaque == DESTAQUE_CURA) cor_vida = Color_GREEN;
    Clic_setFontColor(cor_vida);
    printf("vida : %-2d", vida);
    Clic_resetColor();
    printf(" ");
    Clic_setFontColor(destaque == DESTAQUE_MUNICAO ? Color_GREEN : Color_WHITE);
    printf("x%-2d", municao);
    Clic_resetColor();
}

static int hud_largura_lado(void){
    return 2 + 1 + INTERFACE_NOME_MAX + 1 + 9 + 1 + 3;   /* bloco nome "vida : XX" municao */
}

void interface_desenhar_hud(const Arena *a,
                            char nomes[INTERFACE_NUM_JOGADORES][INTERFACE_NOME_MAX + 1],
                            const int ammo[INTERFACE_NUM_JOGADORES],
                            const int vida[INTERFACE_NUM_JOGADORES],
                            const int pontos[INTERFACE_NUM_JOGADORES],
                            const int cores[INTERFACE_NUM_JOGADORES],
                            const Destaque destaque[INTERFACE_NUM_JOGADORES]){
    int lado = hud_largura_lado();
    int col_esq = 3;                          /* coluna 1 = borda, 2 = margem */
    int col_dir = a->largura - 1 - lado;      /* termina na coluna largura-2 (margem) */
    hud_lado(col_esq, true,  nomes[0], cores[0], vida[0], ammo[0], destaque[0]);
    hud_lado(col_dir, false, nomes[1], cores[1], vida[1], ammo[1], destaque[1]);
    /* placar acumulado no centro, na faixa livre entre os dois lados */
    int livre_ini = col_esq + lado;
    int livre_larg = col_dir - livre_ini;
    char placar[32];
    snprintf(placar, sizeof placar, "%d \u00d7 %d", pontos[0], pontos[1]);
    int larg = largura_texto(placar);
    Clic_move(LINHA_HUD, livre_ini);
    printf("%*s", livre_larg, "");                              /* limpa o placar antigo */
    Clic_move(LINHA_HUD, livre_ini + (livre_larg - larg) / 2);
    Clic_setFontColor(Color_YELLOW);
    printf("%s", placar);
    Clic_resetColor();
    fflush(stdout);
}
/* Escreve o texto centralizado na area de jogo, com folga nas pontas para limpar o fundo. */
static void texto_na_arena(const Arena *a, int linha, const char *texto){
    int larg = largura_texto(texto);
    int util = a->max_c - a->min_c + 1;
    Clic_move(linha, a->min_c + (util - larg) / 2 - 2);
    printf("  %s  ", texto);
}

void interface_mostrar_resultado(const Arena *a, int vencedor, bool salvou,
                                 char nomes[INTERFACE_NUM_JOGADORES][INTERFACE_NOME_MAX + 1]){
    char texto[96];
    int meio = (a->min_l + a->max_l) / 2;
    if(vencedor == 0 || vencedor == 1){
        snprintf(texto, sizeof texto, "%s venceu!  (+1 ponto / -1 para o outro)", nomes[vencedor]);
        Clic_setFontColor(Color_GREEN);
    }else{
        snprintf(texto, sizeof texto, "Empate! Ninguem pontua.");
        Clic_setFontColor(Color_YELLOW);
    }
    texto_na_arena(a, meio - 1, texto);
    Clic_resetColor();
    if(salvou) snprintf(texto, sizeof texto, "Partida salva em %s", ARQUIVO_PARTIDA);
    else       snprintf(texto, sizeof texto, "AVISO: nao foi possivel gravar %s", ARQUIVO_PARTIDA);
    texto_na_arena(a, meio, texto);
    texto_na_arena(a, meio + 1, "ENTER = jogar de novo | ESC = menu");
    fflush(stdout);
}

#define MENU_L       2
#define MENU_C       2
#define MENU_LARGURA 40
#define MENU_ALTURA  15
static void moldura_menu_tela_cheia(int *largura, int *altura){
    *largura = Clic_getScreenWidth();
    *altura = Clic_getScreenHeight() - 1;
    if(*largura < 3) *largura = 3;
    if(*altura < 3) *altura = 3;
    moldura(1, 1, *largura, *altura);
}
/* Retorna a opcao escolhida: 0 = Iniciar partida, 1 = Placar, 2 = Sair. */
int interface_menu(void){
    const char *opcoes[5] = {"Criar partida em rede", "Conectar por IP", "Jogar localmente", "Placar", "Sair"};
    int sel = 0, largura, altura;
    moldura_menu_tela_cheia(&largura, &altura);
    titulo(altura / 2 - 7, largura, Color_CYAN, "ARENA");
    titulo(altura - 2, largura, Color_GRAY, "Setas/W/S + ENTER");
    /* Opcoes centralizadas verticalmente, com espacamento uniforme. */
    int primeira_linha = altura / 2 - 4;
    for(;;){
        for(int i = 0; i < 5; i++){
            char texto[64];
            int linha = primeira_linha + i * 2;
            if(i == sel){
                snprintf(texto, sizeof texto, "%s %s %s", Symbol_ARROW, opcoes[i], "\u2190");
                Clic_setFontColor(Color_YELLOW);
            }else{
                snprintf(texto, sizeof texto, "%s", opcoes[i]);
                Clic_setFontColor(Color_WHITE);
            }
            centralizar(linha, 2, largura - 2, texto);
            Clic_resetColor();
        }
        fflush(stdout);
        int k = Clic_keyCapture();
        switch(k){
            case Key_UP:   case Key_W: sel = (sel + 4) % 5; break;
            case Key_DOWN: case Key_S: sel = (sel + 1) % 5; break;
            case Key_ENTER:            return sel;
            case Key_ESC:              return 4;
            default: break;
        }
    }
}

#define BLOCO_L 8                /* largura do bloco de cor (colunas) */
#define BLOCO_A 3                /* altura do bloco de cor (linhas)   */
#define CAMPO_L (INTERFACE_NOME_MAX + 1)   /* largura do campo de nome (cabe o cursor "_") */
/* Cores disponiveis (evita azul e verde: sao a moldura e a municao). */
static const Color PALETA[] = {
    Color_YELLOW, Color_RED, Color_ORANGE, Color_CYAN, Color_WHITE, Color_MAGENTA
};
#define N_CORES ((int)(sizeof PALETA / sizeof PALETA[0]))
/* Passos da tela: 0 = skin P1, 1 = nome P1, 2 = skin P2, 3 = nome P2 */
#define PASSO_FINAL 3
/* Troca a cor do jogador 'quem' (dir = +1 ou -1), pulando a cor do outro jogador. */
static void mudar_cor(int idx[2], int quem, int dir){
    int prox = idx[quem];
    do{
        prox = (prox + dir + N_CORES) % N_CORES;
    }while(prox == idx[1 - quem]);
    idx[quem] = prox;
}
/* Compara nomes ignorando maiusculas/minusculas. */
static bool nomes_iguais(const char *a, const char *b){
    while(*a && *b){
        if(tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
        a++; b++;
    }
    return *a == *b;
}

static void desenhar_selecao(const int idx[2], char nome[2][INTERFACE_NOME_MAX + 1],
                             int ativo, bool editando, int largura, int altura){
    /* Dois blocos de jogador centralizados, com espacamento proporcional ao terminal. */
    const int bloco_total = 34;
    int base = (largura - bloco_total) / 2 + 1;
    if(base < 2) base = 2;
    int topo = altura / 2 - 5;
    if(topo < 3) topo = 3;
    for(int i = 0; i < 2; i++){
        int col = base + i * 20;
        Clic_move(topo, col);
        Clic_setFontColor(i == ativo ? Color_WHITE : Color_GRAY);
        printf("Player %d", i + 1);
        Clic_resetColor();
        /* Bloco de cor */
        for(int r = 0; r < BLOCO_A; r++){
            Clic_move(topo + 1 + r, col);
            Clic_setBackgroundColor(PALETA[idx[i]]);
            printf("%*s", BLOCO_L, "");
            Clic_resetColor();
        }
        desenhar_texto(topo + 2, col - 2, Color_WHITE, i == ativo ? "<" : " ");
        desenhar_texto(topo + 2, col + BLOCO_L + 1, Color_WHITE, i == ativo ? ">" : " ");
        desenhar_texto(topo + 4, col + BLOCO_L / 2 - 1, Color_WHITE, i == ativo ? "\u25b2" : " ");
        /* Campo do nome */
        char campo[CAMPO_L + 2];
        bool cursor = (i == ativo && editando);
        snprintf(campo, sizeof campo, "%s%s", nome[i], cursor ? "_" : "");
        Clic_move(topo + 6, col - 2);
        Clic_setFontColor(cursor ? Color_YELLOW : (nome[i][0] ? Color_WHITE : Color_GRAY));
        printf("[%-*s]", CAMPO_L, campo);
        Clic_resetColor();
    }
    fflush(stdout);
}

bool interface_escolher_jogadores(int cores[INTERFACE_NUM_JOGADORES],
                                  char nomes[INTERFACE_NUM_JOGADORES][INTERFACE_NOME_MAX + 1]){
    int idx[2] = {0, 1};
    char nome[2][INTERFACE_NOME_MAX + 1] = {"", ""};
    int passo = 0;
    const char *erro = "";
    int largura = Clic_getScreenWidth();
    int altura = Clic_getScreenHeight() - 1;
    if(altura < 3) altura = 3;
    moldura_menu_tela_cheia(&largura, &altura);
    titulo(altura / 2 - 9, largura, Color_CYAN, "Escolha seu personagem");
    for(;;){
        int quem = passo / 2;
        bool editando = (passo % 2 == 1);
        desenhar_selecao(idx, nome, quem, editando, largura, altura);
        Clic_setFontColor(Color_RED);
        centralizar(altura - 5, 2, largura - 2, erro);
        Clic_setFontColor(Color_GRAY);
        centralizar(altura - 3, 2, largura - 2, editando ? "Digite o nome | ENTER confirma"
                                                            : "Setas mudam a cor | ENTER confirma");
        centralizar(altura - 2, 2, largura - 2, "ESC volta");
        Clic_resetColor();
        fflush(stdout);
        int k = Clic_keyCapture();
        if(!editando){
            switch(k){
                case Key_LEFT:  case Key_UP:   mudar_cor(idx, quem, -1); break;
                case Key_RIGHT: case Key_DOWN: mudar_cor(idx, quem, +1); break;
                case Key_ENTER: erro = ""; passo++;                      break;
                case Key_ESC:
                    if(passo == 0) return false;
                    erro = ""; passo--;
                    break;
                default: break;
            }
            continue;
        }
        /* ---- edicao do nome ---- */
        int len = (int)strlen(nome[quem]);
        if(k == Key_ENTER){
            if(len == 0){
                erro = "Digite um nome";
            }else if(quem == 1 && nomes_iguais(nome[0], nome[1])){
                erro = "Nome ja usado pelo Player 1";
            }else{
                erro = "";
                if(passo == PASSO_FINAL){
                    for(int i = 0; i < 2; i++){
                        cores[i] = PALETA[idx[i]];
                        snprintf(nomes[i], INTERFACE_NOME_MAX + 1, "%s", nome[i]);
                    }
                    return true;
                }
                passo++;
            }
        }else if(k == Key_ESC){
            erro = ""; passo--;
        }else if(k == Key_DELETE || k == 8){
            if(len > 0) nome[quem][len - 1] = '\0';
            erro = "";
        }else if(len < INTERFACE_NOME_MAX){
            int ch = 0;
            if(k >= 'a' && k <= 'z')       ch = (len == 0) ? toupper(k) : k;
            else if(k >= '0' && k <= '9')  ch = k;
            else if(k >= 'E' && k <= 'Z')  ch = k;      /* 'A'-'D' colidem com as setas */
            if(ch){
                nome[quem][len]     = (char)ch;
                nome[quem][len + 1] = '\0';
                erro = "";
            }
        }
    }
}

void interface_mostrar_placar(void){
    int d[7];
    char texto[64];
    moldura(MENU_L, MENU_C, MENU_LARGURA, MENU_ALTURA);
    Clic_setFontColor(Color_CYAN);
    centralizar(MENU_L + 2, MENU_C + 1, MENU_LARGURA - 2, "PLACAR");
    Clic_resetColor();
    if(!ler_partida(d)){
        centralizar(MENU_L + 6, MENU_C + 1, MENU_LARGURA - 2, "Nenhuma partida registrada ainda.");
    }else{
        centralizar(MENU_L + 4, MENU_C + 1, MENU_LARGURA - 2, "Pontos acumulados");
        snprintf(texto, sizeof texto, "Player 1: %d", d[5]);
        centralizar(MENU_L + 5, MENU_C + 1, MENU_LARGURA - 2, texto);
        snprintf(texto, sizeof texto, "Player 2: %d", d[6]);
        centralizar(MENU_L + 6, MENU_C + 1, MENU_LARGURA - 2, texto);
        centralizar(MENU_L + 8, MENU_C + 1, MENU_LARGURA - 2, "Ultima partida");
        if(d[0] == 1 || d[0] == 2) snprintf(texto, sizeof texto, "Vencedor: Player %d", d[0]);
        else                       snprintf(texto, sizeof texto, "Vencedor: empate");
        centralizar(MENU_L + 9, MENU_C + 1, MENU_LARGURA - 2, texto);
        snprintf(texto, sizeof texto, "Vida: P1 %d | P2 %d", d[1], d[2]);
        centralizar(MENU_L + 10, MENU_C + 1, MENU_LARGURA - 2, texto);
        snprintf(texto, sizeof texto, "Municao: P1 %d | P2 %d", d[3], d[4]);
        centralizar(MENU_L + 11, MENU_C + 1, MENU_LARGURA - 2, texto);
    }
    Clic_setFontColor(Color_GRAY);
    centralizar(MENU_L + MENU_ALTURA - 2, MENU_C + 1, MENU_LARGURA - 2, "ENTER ou ESC para voltar");
    Clic_resetColor();
    fflush(stdout);
    confirmar();
}

/* Telas de rede: somente a interface conhece o teclado e o terminal. */
void interface_aviso(const char *texto, const char *detalhe){
    int l,a; moldura_menu_tela_cheia(&l,&a);
    titulo(a/2-2,l,Color_CYAN,texto);
    titulo(a/2,l,Color_WHITE,detalhe);
    fflush(stdout);
}
void interface_erro_rede(const char *texto){
    interface_aviso(texto,"ENTER ou ESC para voltar");
    confirmar();
}
bool interface_cancelou(void){ return Clic_keyCaptureNonBlocking()==Key_ESC; }
bool interface_campo(const char *rotulo, char *texto, int max, bool ip){
    int n=0; texto[0]=0;
    interface_aviso(rotulo,"ENTER confirma | ESC cancela");
    for(;;){
        titulo(Clic_getScreenHeight()/2+2,Clic_getScreenWidth(),Color_YELLOW,texto);
        fflush(stdout);
        int k=Clic_keyCapture();
        if(k==Key_ESC) return false;
        if(k==Key_ENTER && n) return true;
        if(k==Key_DELETE || k==8){ if(n) texto[--n]=0; }
        else if(n<max && ((k>='0' && k<='9') || (ip?k=='.':(k>='a' && k<='z') || (k>='E' && k<='Z')))){
            texto[n++]=(char)k; texto[n]=0;
        }
    }
}
bool interface_personagem_rede(char *nome, int *cor, int proibida){
    if(!interface_campo("Digite seu nome",nome,INTERFACE_NOME_MAX,false)) return false;
    int i=0;
    if((int)PALETA[i]==proibida) i++;
    interface_aviso("Escolha sua cor","Setas mudam | ENTER confirma | ESC cancela");
    for(;;){
        Clic_move(Clic_getScreenHeight()/2+2,Clic_getScreenWidth()/2-3);
        Clic_setBackgroundColor(PALETA[i]); printf("        "); Clic_resetColor(); fflush(stdout);
        int k=Clic_keyCapture();
        if(k==Key_ESC) return false;
        if(k==Key_ENTER){ *cor=PALETA[i]; return true; }
        if(k==Key_LEFT || k==Key_RIGHT){
            do { i=(i+(k==Key_LEFT?N_CORES-1:1))%N_CORES; } while((int)PALETA[i]==proibida);
        }
    }
}
