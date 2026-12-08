#ifndef SOFTWARE_H
#define SOFTWARE_H

#include <stdbool.h>

#define MAX_CARTAS    22
#define NUM_ANIMAIS   12
#define TEMPO_ESPERA  1.0                  /* segundos mostrando um par errado */
#define ARQUIVO_SAVE  "progresso.txt"

typedef struct {
    int  animal;        /* 0 .. NUM_ANIMAIS-1 */
    bool virada;
    bool encontrada;
} Carta;

typedef struct {
    Carta *cartas;      /* vetor alocado dinamicamente */
    int    qtd;
    int    primeira;    /* indice da 1a carta escolhida, ou -1 */
    int    segunda;     /* indice da 2a carta escolhida, ou -1 */
    int    tentativas;
    int    pares;
    double espera;      /* tempo restante para desvirar um par errado */
} Jogo;

bool iniciar_jogo(Jogo *j, int qtd);
void liberar_jogo(Jogo *j);
void escolher_carta(Jogo *j, int indice);
void atualizar_jogo(Jogo *j, double dt);
bool jogo_terminado(const Jogo *j);
int  obter_pontuacao(const Jogo *j);

bool salvar_jogo(const Jogo *j);
bool carregar_jogo(Jogo *j);
bool existe_jogo_salvo(void);
void apagar_jogo_salvo(void);

#endif
