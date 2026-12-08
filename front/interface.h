#ifndef INTERFACE_H
#define INTERFACE_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include "../software/software.h"

typedef enum { TELA_MENU, TELA_NOVO_JOGO, TELA_JOGO, TELA_SAIR } Tela;

typedef enum {
    ESTILO_NORMAL,
    ESTILO_PERIGO,
    ESTILO_SELECIONADO,
    ESTILO_DESABILITADO
} EstiloBotao;

typedef struct {
    float x, y, w, h;
    const char *texto;
} Botao;

typedef struct {
    ALLEGRO_DISPLAY *janela;
    ALLEGRO_EVENT_QUEUE *fila;
    ALLEGRO_TIMER *timer;
    ALLEGRO_BITMAP *fundo;
    ALLEGRO_FONT *fonte_titulo;
    ALLEGRO_FONT *fonte_botao;
    ALLEGRO_FONT *fonte_texto;
    ALLEGRO_BITMAP *animais[NUM_ANIMAIS];
    ALLEGRO_BITMAP *estrela;
} Recursos;

typedef struct {
    Tela tela;
    int qtd_cartas;          /* opcao escolhida na tela de Novo Jogo */
    bool existe_jogo_salvo;  /* habilita o botao "Continuar" */
    float mouse_x, mouse_y;
    double tempo_aviso;      /* segundos restantes da mensagem na tela */
    const char *aviso;
} Estado;

typedef enum { ACAO_NADA, ACAO_CARTA, ACAO_SALVAR, ACAO_MENU } AcaoJogo;

bool inicializar(Recursos *r);
void finalizar(Recursos *r);
void desenhar_menu(const Recursos *r, const Estado *e);
void desenhar_novo_jogo(const Recursos *r, const Estado *e);
void desenhar_tela_jogo(const Recursos *r, const Estado *e, const Jogo *j);
void clique_menu(Estado *e);
void clique_novo_jogo(Estado *e);
AcaoJogo clique_jogo(const Estado *e, const Jogo *j, int *carta);

#endif
