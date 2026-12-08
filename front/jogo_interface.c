/*
 * Memory Mania - Interface grafica (Allegro 5)
 *
 * Telas: Menu Inicial, Novo Jogo, Jogo-Andamento e Jogo-Concluido.
 *
 * Arquivos necessarios na MESMA pasta do programa:
 *   - Imagens/fundo.png    (imagem de fundo)
 *   - Imagens/estrela.*    (desenhada no verso das cartas)
 *   - Imagens/<animais>    (qualquer outra imagem da pasta vira uma figura de carta,
 *                           ate o maximo de MAX_ANIMAIS)
 *   - fonte.ttf            (opcional: se nao existir, usa uma fonte do Windows)
 *
 * A logica do jogo aqui e MINIMA (so para testar a interface). Os pontos onde
 * a logica real deve entrar estao marcados com "TODO" e concentrados nas
 * funcoes jogo_*().
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include "jogo_interface.h"
/* ------------------------------------------------------------------ */
/* Configuracoes gerais                                                */
/* ------------------------------------------------------------------ */

#define LARGURA 1120            /* proporcao 16:10, igual a imagem de fundo */
#define ALTURA   700
#define FPS       60.0
#define PASTA_IMAGENS "Imagens"
#define ARQUIVO_FUNDO PASTA_IMAGENS "/fundo.png"
#define ARQUIVO_FONTE "fonte.ttf"

#define COLUNAS_CARTAS 4
#define MAX_CARTAS     22
#define MAX_ANIMAIS    12       /* quantidade de figuras de animais carregadas */
#define SUAVIZAR_IMAGENS_CARTAS 0   /* 1 = suaviza as imagens (bom para desenhos grandes);
                                       0 = pixels nitidos (bom para pixel art) */
#define MARGEM_GRADE   24.0f    /* margem interna do painel de cartas */
#define ESPACO_GRADE   16.0f    /* espaco entre as cartas */
#define TEMPO_CONFERIR 0.8      /* segundos que um par errado fica visivel */

/* ------------------------------------------------------------------ */
/* Tipos                                                               */
/* ------------------------------------------------------------------ */

typedef enum {
    TELA_MENU,
    TELA_NOVO_JOGO,
    TELA_JOGO,
    TELA_CONCLUIDO,
    TELA_SAIR
} Tela;

typedef enum {
    ESTILO_NORMAL,
    ESTILO_PERIGO,
    ESTILO_SELECIONADO,
    ESTILO_DESABILITADO
} EstiloBotao;

/* Retangulo com texto (usado para botoes e tambem para paineis) */
typedef struct {
    float x, y, w, h;
    const char *texto;
} Botao;

/* Posicoes das cartas dentro de um painel (4 colunas, ultima fileira centralizada) */
typedef struct {
    Botao painel;
    int qtd, linhas;
    float carta_w, carta_h, espaco, y0;
} Grade;

typedef struct {
    int id;             /* numero do animal; cartas com o mesmo id formam um par */
    bool virada;
    bool encontrada;    /* par ja encontrado: a carta some do tabuleiro */
} Carta;

typedef struct {
    Carta cartas[MAX_CARTAS];
    int qtd;
    int pontos;
    int pares_restantes;
    int primeira, segunda;      /* cartas viradas na jogada atual (-1 = nenhuma) */
    double prazo_conferencia;   /* instante em que o par sera conferido */
} Jogo;

typedef struct {
    ALLEGRO_DISPLAY *janela;
    ALLEGRO_EVENT_QUEUE *fila;
    ALLEGRO_TIMER *timer;
    ALLEGRO_BITMAP *fundo;
    ALLEGRO_BITMAP *estrela;                /* desenhada no verso das cartas */
    ALLEGRO_BITMAP *animais[MAX_ANIMAIS];   /* figuras das cartas */
    int qtd_animais;
    ALLEGRO_FONT *fonte_titulo;
    ALLEGRO_FONT *fonte_media;
    ALLEGRO_FONT *fonte_botao;
    ALLEGRO_FONT *fonte_texto;
} Recursos;

typedef struct {
    Tela tela;
    int qtd_cartas;          /* opcao escolhida na tela de Novo Jogo */
    bool existe_jogo_salvo;  /* habilita o botao "Continuar" */
    int animais_disponiveis; /* quantas figuras de animais foram carregadas */
    Jogo jogo;
    int pontuacao_final;
    float mouse_x, mouse_y;
} Estado;

static const int OPCOES_CARTAS[3] = { 18, 20, 22 };

/* ------------------------------------------------------------------ */
/* Posicoes dos botoes e paineis (proporcoes tiradas do rascunho)      */
/* ------------------------------------------------------------------ */

/* ---- Menu inicial ---- */
static Botao botao_novo_jogo(void)
{
    Botao b = { 0.04f * LARGURA, 0.100f * ALTURA, 0.33f * LARGURA, 0.09f * ALTURA, "Novo Jogo" };
    return b;
}

static Botao botao_continuar(void)
{
    Botao b = { 0.04f * LARGURA, 0.245f * ALTURA, 0.33f * LARGURA, 0.09f * ALTURA, "Continuar" };
    return b;
}

static Botao botao_sair_menu(void)
{
    Botao b = { 0.04f * LARGURA, 0.830f * ALTURA, 0.33f * LARGURA, 0.09f * ALTURA, "Sair do jogo" };
    return b;
}

static Botao painel_menu(void)
{
    Botao p = { 0.455f * LARGURA, 0.075f * ALTURA, 0.466f * LARGURA, 0.877f * ALTURA, "" };
    return p;
}

/* ---- Novo jogo ---- */
static Botao botao_opcao_cartas(int indice)
{
    static const char *textos[3] = { "18", "20", "22" };
    Botao b = { 0.136f * LARGURA, (0.174f + 0.187f * indice) * ALTURA,
                0.100f * LARGURA, 0.142f * ALTURA, textos[indice] };
    return b;
}

static Botao botao_comecar(void)
{
    Botao b = { 0.093f * LARGURA, 0.828f * ALTURA, 0.204f * LARGURA, 0.091f * ALTURA, "COMEÇAR" };
    return b;
}

static Botao painel_previa_novo_jogo(void)
{
    Botao p = { 0.418f * LARGURA, 0.059f * ALTURA, 0.465f * LARGURA, 0.868f * ALTURA, "" };
    return p;
}

/* ---- Jogo em andamento ---- */
static Botao painel_tabuleiro(void)
{
    Botao p = { 0.267f * LARGURA, 0.107f * ALTURA, 0.466f * LARGURA, 0.871f * ALTURA, "" };
    return p;
}

static Botao botao_sair_partida(void)
{
    Botao b = { 0.821f * LARGURA, 0.903f * ALTURA, 0.087f * LARGURA, 0.065f * ALTURA, "Sair" };
    return b;
}

/* Botao provisorio para chegar na tela de conclusao sem terminar a partida */
static Botao botao_concluir_teste(void)
{
    Botao b = { 0.04f * LARGURA, 0.903f * ALTURA, 0.20f * LARGURA, 0.065f * ALTURA, "Concluir (teste)" };
    return b;
}

/* ---- Jogo concluido ---- */
static Botao painel_titulo_concluido(void)
{
    Botao p = { 0.055f * LARGURA, 0.068f * ALTURA, 0.465f * LARGURA, 0.879f * ALTURA, "" };
    return p;
}

static Botao caixa_pontuacao_final(void)
{
    float w = 0.14f * LARGURA, h = 0.10f * ALTURA;
    Botao b = { 0.745f * LARGURA - w / 2.0f, 0.156f * ALTURA, w, h, "" };
    return b;
}

static Botao botao_jogar_novamente(void)
{
    Botao b = { 0.575f * LARGURA, 0.541f * ALTURA, 0.37f * LARGURA, 0.091f * ALTURA, "Jogar Novamente" };
    return b;
}

static Botao botao_voltar_menu(void)
{
    Botao b = { 0.575f * LARGURA, 0.674f * ALTURA, 0.37f * LARGURA, 0.091f * ALTURA, "Voltar ao Menu Inicial" };
    return b;
}

static Botao botao_sair_concluido(void)
{
    Botao b = { 0.575f * LARGURA, 0.885f * ALTURA, 0.37f * LARGURA, 0.080f * ALTURA, "Sair do jogo" };
    return b;
}

/* ------------------------------------------------------------------ */
/* Utilitarios                                                         */
/* ------------------------------------------------------------------ */

/* Cor com transparencia (o Allegro espera os canais ja multiplicados pelo alfa) */
static ALLEGRO_COLOR criar_cor(int r, int g, int b, int a)
{
    return al_map_rgba(r * a / 255, g * a / 255, b * a / 255, a);
}

static bool mouse_sobre(const Estado *e, Botao b)
{
    return e->mouse_x >= b.x && e->mouse_x <= b.x + b.w &&
           e->mouse_y >= b.y && e->mouse_y <= b.y + b.h;
}

static ALLEGRO_FONT *carregar_fonte(int tamanho)
{
    const char *caminhos[] = {
        ARQUIVO_FONTE,
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
    };
    int total = (int)(sizeof(caminhos) / sizeof(caminhos[0]));

    for (int i = 0; i < total; i++) {
        ALLEGRO_FONT *f = al_load_ttf_font(caminhos[i], tamanho, 0);
        if (f) return f;
    }
    return al_create_builtin_font();  /* ultimo recurso: fonte pequena embutida */
}

/* ------------------------------------------------------------------ */
/* Grade de cartas                                                     */
/* ------------------------------------------------------------------ */

static Grade criar_grade(Botao painel, int qtd, float margem, float espaco)
{
    const float proporcao = 0.8f;   /* largura / altura da carta */
    Grade g;

    g.painel = painel;
    g.qtd = qtd;
    g.espaco = espaco;
    g.linhas = (qtd + COLUNAS_CARTAS - 1) / COLUNAS_CARTAS;

    /* tamanho das cartas: o maior que cabe no painel */
    float area_w = painel.w - 2 * margem;
    float area_h = painel.h - 2 * margem;
    float carta_w_max = (area_w - (COLUNAS_CARTAS - 1) * espaco) / COLUNAS_CARTAS;
    float carta_h_max = (area_h - (g.linhas - 1) * espaco) / g.linhas;

    g.carta_w = carta_h_max * proporcao;
    if (g.carta_w > carta_w_max) g.carta_w = carta_w_max;
    g.carta_h = g.carta_w / proporcao;

    float altura_total = g.linhas * g.carta_h + (g.linhas - 1) * espaco;
    g.y0 = painel.y + (painel.h - altura_total) / 2.0f;
    return g;
}

/* Retangulo da carta numero "indice" (a ultima fileira fica centralizada) */
static Botao retangulo_carta(const Grade *g, int indice)
{
    int linha = indice / COLUNAS_CARTAS;
    int col = indice % COLUNAS_CARTAS;
    int na_linha = (linha == g->linhas - 1) ? g->qtd - COLUNAS_CARTAS * (g->linhas - 1)
                                            : COLUNAS_CARTAS;
    float largura_linha = na_linha * g->carta_w + (na_linha - 1) * g->espaco;
    float x0 = g->painel.x + (g->painel.w - largura_linha) / 2.0f;

    Botao r = { x0 + col * (g->carta_w + g->espaco),
                g->y0 + linha * (g->carta_h + g->espaco),
                g->carta_w, g->carta_h, "" };
    return r;
}

/* ------------------------------------------------------------------ */
/* Logica minima do jogo (placeholder)  -  TODO: trocar pela logica real */
/* ------------------------------------------------------------------ */

static void jogo_iniciar(Jogo *j, int qtd, int qtd_animais)
{
    int pares = qtd / 2;
    int universo = (qtd_animais > pares) ? qtd_animais : pares;   /* ids possiveis */
    int ids[MAX_CARTAS];

    /* sorteia quais animais entram nesta partida */
    for (int i = 0; i < universo; i++) ids[i] = i;
    for (int i = universo - 1; i > 0; i--) {
        int k = rand() % (i + 1);
        int tmp = ids[i];
        ids[i] = ids[k];
        ids[k] = tmp;
    }

    j->qtd = qtd;
    j->pontos = 0;
    j->pares_restantes = qtd / 2;
    j->primeira = -1;
    j->segunda = -1;
    j->prazo_conferencia = 0;

    for (int i = 0; i < qtd; i++) {
        j->cartas[i].id = ids[i / 2];       /* id = numero do animal (2 cartas por id) */
        j->cartas[i].virada = false;
        j->cartas[i].encontrada = false;
    }
    for (int i = qtd - 1; i > 0; i--) {     /* embaralha */
        int k = rand() % (i + 1);
        Carta tmp = j->cartas[i];
        j->cartas[i] = j->cartas[k];
        j->cartas[k] = tmp;
    }
}

static void jogo_clicar_carta(Jogo *j, int indice)
{
    Carta *c = &j->cartas[indice];

    if (j->segunda != -1) return;           /* esperando conferir o par anterior */
    if (c->virada || c->encontrada) return;

    c->virada = true;
    if (j->primeira == -1) {
        j->primeira = indice;
    } else {
        j->segunda = indice;
        j->prazo_conferencia = al_get_time() + TEMPO_CONFERIR;
    }
}

/* Chamada a cada quadro: confere o par depois de um tempo */
static void jogo_atualizar(Jogo *j)
{
    if (j->segunda == -1 || al_get_time() < j->prazo_conferencia) return;

    Carta *a = &j->cartas[j->primeira];
    Carta *b = &j->cartas[j->segunda];

    if (a->id == b->id) {
        a->encontrada = true;
        b->encontrada = true;
        j->pontos += 100;
        j->pares_restantes--;
    } else {
        a->virada = false;
        b->virada = false;
        j->pontos -= 10;
        if (j->pontos < 0) j->pontos = 0;
    }
    j->primeira = -1;
    j->segunda = -1;
}

static bool jogo_concluido(const Jogo *j)
{
    return j->pares_restantes == 0;
}

/* ------------------------------------------------------------------ */
/* Transicoes entre telas                                              */
/* ------------------------------------------------------------------ */

static void finalizar_partida(Estado *e)
{
    e->pontuacao_final = e->jogo.pontos;
    e->existe_jogo_salvo = false;
    e->tela = TELA_CONCLUIDO;
}

/* "Sair" da partida: guarda o jogo para o botao Continuar do menu */
static void salvar_e_voltar_ao_menu(Estado *e)
{
    e->existe_jogo_salvo = true;
    e->tela = TELA_MENU;
}

/* ------------------------------------------------------------------ */
/* Inicializacao e finalizacao                                         */
/* ------------------------------------------------------------------ */

static void finalizar(Recursos *r)
{
    if (r->fonte_titulo) al_destroy_font(r->fonte_titulo);
    if (r->fonte_media)  al_destroy_font(r->fonte_media);
    if (r->fonte_botao)  al_destroy_font(r->fonte_botao);
    if (r->fonte_texto)  al_destroy_font(r->fonte_texto);
    if (r->fundo)        al_destroy_bitmap(r->fundo);
    if (r->estrela)      al_destroy_bitmap(r->estrela);
    for (int i = 0; i < r->qtd_animais; i++)
        if (r->animais[i]) al_destroy_bitmap(r->animais[i]);
    if (r->timer)        al_destroy_timer(r->timer);
    if (r->fila)         al_destroy_event_queue(r->fila);
    if (r->janela)       al_destroy_display(r->janela);
}

/* Nome do arquivo sem pasta e sem extensao, em minusculas (ex.: "Imagens/Estrela.png" -> "estrela") */
static void nome_base_minusculo(const char *caminho, char *saida, size_t tamanho)
{
    const char *base = caminho;
    size_t n = 0;

    for (const char *p = caminho; *p; p++)
        if (*p == '/' || *p == '\\') base = p + 1;

    for (const char *c = base; *c && *c != '.' && n < tamanho - 1; c++)
        saida[n++] = (char)tolower((unsigned char)*c);
    saida[n] = '\0';
}

/*
 * Le a pasta Imagens:
 *   - "fundo"   -> ignorado aqui (carregado a parte)
 *   - "estrela" -> verso das cartas
 *   - qualquer outra imagem -> figura de animal (ate MAX_ANIMAIS)
 */
static void carregar_imagens_cartas(Recursos *r)
{
    int flags_antigas = al_get_new_bitmap_flags();
    ALLEGRO_FS_ENTRY *pasta = al_create_fs_entry(PASTA_IMAGENS);

    if (SUAVIZAR_IMAGENS_CARTAS)
        al_set_new_bitmap_flags(flags_antigas | ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR);

    if (pasta && al_open_directory(pasta)) {
        ALLEGRO_FS_ENTRY *arquivo;

        while ((arquivo = al_read_directory(pasta)) != NULL) {
            const char *caminho = al_get_fs_entry_name(arquivo);
            char nome[64];

            nome_base_minusculo(caminho, nome, sizeof(nome));

            if (!(al_get_fs_entry_mode(arquivo) & ALLEGRO_FILEMODE_ISDIR) &&
                strcmp(nome, "fundo") != 0) {
                ALLEGRO_BITMAP *img = al_load_bitmap(caminho);   /* ignora o que nao for imagem */

                if (img && strcmp(nome, "estrela") == 0 && !r->estrela) {
                    r->estrela = img;
                } else if (img && r->qtd_animais < MAX_ANIMAIS) {
                    r->animais[r->qtd_animais++] = img;
                } else if (img) {
                    al_destroy_bitmap(img);
                }
            }
            al_destroy_fs_entry(arquivo);
        }
        al_close_directory(pasta);
    } else {
        fprintf(stderr, "Aviso: nao consegui abrir a pasta '%s'.\n", PASTA_IMAGENS);
    }
    if (pasta) al_destroy_fs_entry(pasta);

    al_set_new_bitmap_flags(flags_antigas);

    fprintf(stderr, "Imagens das cartas: %d animais, estrela %s.\n",
            r->qtd_animais, r->estrela ? "ok" : "NAO encontrada");
}

static bool inicializar(Recursos *r)
{
    if (!al_init()) {
        fprintf(stderr, "Erro: nao foi possivel iniciar o Allegro.\n");
        return false;
    }
    if (!al_init_image_addon() || !al_init_primitives_addon() ||
        !al_init_font_addon()  || !al_init_ttf_addon()) {
        fprintf(stderr, "Erro: falha ao iniciar os addons do Allegro.\n");
        return false;
    }
    if (!al_install_mouse() || !al_install_keyboard()) {
        fprintf(stderr, "Erro: falha ao instalar mouse/teclado.\n");
        return false;
    }

    r->janela = al_create_display(LARGURA, ALTURA);
    r->timer  = al_create_timer(1.0 / FPS);
    r->fila   = al_create_event_queue();
    if (!r->janela || !r->timer || !r->fila) {
        fprintf(stderr, "Erro: falha ao criar janela, timer ou fila de eventos.\n");
        return false;
    }
    al_set_window_title(r->janela, "Memory Mania");

    al_register_event_source(r->fila, al_get_display_event_source(r->janela));
    al_register_event_source(r->fila, al_get_timer_event_source(r->timer));
    al_register_event_source(r->fila, al_get_mouse_event_source());
    al_register_event_source(r->fila, al_get_keyboard_event_source());

    r->fundo = al_load_bitmap(ARQUIVO_FUNDO);
    if (!r->fundo)
        fprintf(stderr, "Aviso: nao achei '%s'. Usando cor solida no fundo.\n", ARQUIVO_FUNDO);

    carregar_imagens_cartas(r);

    r->fonte_titulo = carregar_fonte((int)(0.120f * ALTURA));
    r->fonte_media  = carregar_fonte((int)(0.075f * ALTURA));
    r->fonte_botao  = carregar_fonte((int)(0.045f * ALTURA));
    r->fonte_texto  = carregar_fonte((int)(0.040f * ALTURA));

    al_start_timer(r->timer);
    return true;
}

/* ------------------------------------------------------------------ */
/* Funcoes de desenho - basicas                                        */
/* ------------------------------------------------------------------ */

static void desenhar_fundo(const Recursos *r)
{
    if (r->fundo) {
        al_draw_scaled_bitmap(r->fundo,
                              0, 0, al_get_bitmap_width(r->fundo), al_get_bitmap_height(r->fundo),
                              0, 0, LARGURA, ALTURA, 0);
    } else {
        al_clear_to_color(al_map_rgb(40, 30, 110));
    }
}

static void desenhar_texto_contorno(ALLEGRO_FONT *fonte, ALLEGRO_COLOR texto, ALLEGRO_COLOR contorno,
                                    float x, float y, int flags, const char *s, int espessura)
{
    for (int dx = -espessura; dx <= espessura; dx += espessura)
        for (int dy = -espessura; dy <= espessura; dy += espessura)
            if (dx != 0 || dy != 0)
                al_draw_text(fonte, contorno, x + dx, y + dy, flags, s);
    al_draw_text(fonte, texto, x, y, flags, s);
}

/* Texto centralizado em (cx, cy); se for largo demais, e encolhido para caber */
static void desenhar_texto_ajustado(const ALLEGRO_FONT *fonte, ALLEGRO_COLOR cor,
                                    float cx, float cy, float largura_max, const char *s)
{
    float largura = (float)al_get_text_width(fonte, s);
    float altura = (float)al_get_font_line_height(fonte);
    float escala = (largura > largura_max) ? largura_max / largura : 1.0f;
    ALLEGRO_TRANSFORM t;

    al_identity_transform(&t);
    al_scale_transform(&t, escala, escala);
    al_translate_transform(&t, cx, cy);
    al_use_transform(&t);

    al_draw_text(fonte, cor, 0, -altura / 2.0f, ALLEGRO_ALIGN_CENTRE, s);

    al_identity_transform(&t);
    al_use_transform(&t);
}

static void desenhar_linha_tracejada(float x1, float y1, float x2, float y2,
                                     ALLEGRO_COLOR cor, float espessura)
{
    const float traco = 10.0f, vao = 7.0f;
    float dx = x2 - x1, dy = y2 - y1;
    float comprimento = sqrtf(dx * dx + dy * dy);
    float ux = dx / comprimento, uy = dy / comprimento;

    for (float p = 0; p < comprimento; p += traco + vao) {
        float fim = p + traco;
        if (fim > comprimento) fim = comprimento;
        al_draw_line(x1 + ux * p, y1 + uy * p, x1 + ux * fim, y1 + uy * fim, cor, espessura);
    }
}

static void desenhar_botao(const Recursos *r, Botao b, EstiloBotao estilo, bool hover)
{
    ALLEGRO_COLOR preenchimento, borda, texto;
    const float raio = 14.0f;
    float x2 = b.x + b.w, y2 = b.y + b.h;

    switch (estilo) {
    case ESTILO_PERIGO:
        preenchimento = hover ? criar_cor(130, 20, 55, 235) : criar_cor(10, 20, 70, 205);
        borda  = criar_cor(255, 70, 90, 255);
        texto  = criar_cor(255, 150, 160, 255);
        break;
    case ESTILO_SELECIONADO:
        preenchimento = criar_cor(255, 105, 220, 245);
        borda  = criar_cor(255, 255, 255, 255);
        texto  = criar_cor(20, 20, 80, 255);
        break;
    case ESTILO_DESABILITADO:
        preenchimento = criar_cor(10, 20, 70, 110);
        borda  = criar_cor(160, 160, 215, 255);
        texto  = criar_cor(160, 160, 215, 255);
        break;
    default: /* ESTILO_NORMAL */
        preenchimento = hover ? criar_cor(70, 55, 170, 240) : criar_cor(10, 20, 70, 205);
        borda  = hover ? criar_cor(255, 105, 220, 255) : criar_cor(90, 200, 255, 255);
        texto  = criar_cor(255, 255, 255, 255);
        break;
    }

    al_draw_filled_rounded_rectangle(b.x, b.y, x2, y2, raio, raio, preenchimento);

    if (estilo == ESTILO_DESABILITADO) {
        desenhar_linha_tracejada(b.x, b.y, x2, b.y, borda, 2.5f);
        desenhar_linha_tracejada(x2, b.y, x2, y2, borda, 2.5f);
        desenhar_linha_tracejada(x2, y2, b.x, y2, borda, 2.5f);
        desenhar_linha_tracejada(b.x, y2, b.x, b.y, borda, 2.5f);
    } else {
        al_draw_rounded_rectangle(b.x, b.y, x2, y2, raio, raio, borda, 3.0f);
    }

    desenhar_texto_ajustado(r->fonte_botao, texto, b.x + b.w / 2.0f, b.y + b.h / 2.0f,
                            b.w - 24.0f, b.texto);
}

/* Painel escuro semitransparente (quadro do baralho / quadro do titulo) */
static void desenhar_painel(Botao p)
{
    al_draw_filled_rounded_rectangle(p.x, p.y, p.x + p.w, p.y + p.h, 18, 18,
                                     criar_cor(10, 20, 70, 190));
    al_draw_rounded_rectangle(p.x, p.y, p.x + p.w, p.y + p.h, 18, 18,
                              criar_cor(90, 200, 255, 255), 3.0f);
}

/* ------------------------------------------------------------------ */
/* Funcoes de desenho - cartas e titulos                               */
/* ------------------------------------------------------------------ */

/* Desenha a imagem inteira dentro do retangulo, centralizada e sem deformar */
static void desenhar_bitmap_ajustado(ALLEGRO_BITMAP *img, float x, float y, float w, float h)
{
    float img_w = (float)al_get_bitmap_width(img);
    float img_h = (float)al_get_bitmap_height(img);
    float escala = w / img_w;

    if (h / img_h < escala) escala = h / img_h;

    float dw = img_w * escala, dh = img_h * escala;
    al_draw_scaled_bitmap(img, 0, 0, img_w, img_h, x + (w - dw) / 2.0f, y + (h - dh) / 2.0f, dw, dh, 0);
}

/* Verso da carta (virada para baixo): a estrela fica desenhada no centro */
static void desenhar_carta_verso(const Recursos *r, Botao c, bool destaque)
{
    ALLEGRO_COLOR borda = destaque ? criar_cor(255, 255, 255, 255) : criar_cor(255, 105, 220, 255);
    float margem_estrela = c.w * 0.18f;

    al_draw_filled_rounded_rectangle(c.x, c.y, c.x + c.w, c.y + c.h, 8, 8,
                                     destaque ? criar_cor(125, 95, 230, 255)
                                              : criar_cor(95, 70, 200, 255));
    al_draw_rounded_rectangle(c.x, c.y, c.x + c.w, c.y + c.h, 8, 8, borda, 2.5f);
    al_draw_rounded_rectangle(c.x + 7, c.y + 7, c.x + c.w - 7, c.y + c.h - 7, 5, 5,
                              criar_cor(150, 220, 255, 200), 1.5f);

    if (r->estrela)
        desenhar_bitmap_ajustado(r->estrela, c.x + margem_estrela, c.y + margem_estrela,
                                 c.w - 2 * margem_estrela, c.h - 2 * margem_estrela);
}

/* Frente da carta (virada para cima): fundo claro com a figura do animal */
static void desenhar_carta_frente(const Recursos *r, Botao c, int id)
{
    float margem_animal = c.w * 0.12f;

    al_draw_filled_rounded_rectangle(c.x, c.y, c.x + c.w, c.y + c.h, 8, 8,
                                     criar_cor(255, 240, 252, 255));

    if (id < r->qtd_animais && r->animais[id]) {
        desenhar_bitmap_ajustado(r->animais[id], c.x + margem_animal, c.y + margem_animal,
                                 c.w - 2 * margem_animal, c.h - 2 * margem_animal);
    } else {
        /* sem imagem para este id: mostra uma letra no lugar */
        char letra[2] = { (char)('A' + id), '\0' };
        float altura = (float)al_get_font_line_height(r->fonte_media);
        al_draw_text(r->fonte_media, al_map_rgb(40, 30, 120),
                     c.x + c.w / 2.0f, c.y + c.h / 2.0f - altura / 2.0f, ALLEGRO_ALIGN_CENTRE, letra);
    }

    al_draw_rounded_rectangle(c.x, c.y, c.x + c.w, c.y + c.h, 8, 8,
                              criar_cor(255, 105, 220, 255), 2.5f);
}

/* "Memory Mania" na diagonal, centralizado dentro de um painel */
static void desenhar_titulo_no_painel(const Recursos *r, Botao painel)
{
    const float angulo = 0.95f;     /* radianos: texto "descendo" para a direita */
    const char *titulo = "Memory Mania";
    float L = (float)al_get_text_width(r->fonte_titulo, titulo);
    float H = (float)al_get_font_line_height(r->fonte_titulo);
    ALLEGRO_TRANSFORM t;

    /* tamanho que o texto inclinado ocupa; encolhe se nao couber no painel */
    float ocupa_x = L * cosf(angulo) + H * sinf(angulo);
    float ocupa_y = L * sinf(angulo) + H * cosf(angulo);
    float escala = 1.0f;
    if ((painel.w - 48) / ocupa_x < escala) escala = (painel.w - 48) / ocupa_x;
    if ((painel.h - 48) / ocupa_y < escala) escala = (painel.h - 48) / ocupa_y;

    al_identity_transform(&t);
    al_scale_transform(&t, escala, escala);
    al_rotate_transform(&t, angulo);
    al_translate_transform(&t, painel.x + painel.w / 2.0f, painel.y + painel.h / 2.0f);
    al_use_transform(&t);

    desenhar_texto_contorno(r->fonte_titulo, al_map_rgb(255, 130, 235), al_map_rgb(20, 20, 80),
                            0, -H / 2.0f, ALLEGRO_ALIGN_CENTRE, titulo, 3);

    al_identity_transform(&t);
    al_use_transform(&t);
}

/* Palavra escrita na vertical, uma letra embaixo da outra */
static void desenhar_palavra_vertical(const Recursos *r, const char *palavra,
                                      float cx, float y_primeira_letra, float espacamento)
{
    float H = (float)al_get_font_line_height(r->fonte_media);

    for (int i = 0; palavra[i] != '\0'; i++) {
        char letra[2] = { palavra[i], '\0' };
        desenhar_texto_contorno(r->fonte_media, al_map_rgb(255, 255, 255), al_map_rgb(20, 20, 80),
                                cx, y_primeira_letra + i * espacamento - H / 2.0f,
                                ALLEGRO_ALIGN_CENTRE, letra, 2);
    }
}

/* ------------------------------------------------------------------ */
/* Telas                                                               */
/* ------------------------------------------------------------------ */

static void desenhar_menu(const Recursos *r, const Estado *e)
{
    Botao novo = botao_novo_jogo(), cont = botao_continuar(), sair = botao_sair_menu();
    Botao painel = painel_menu();

    desenhar_fundo(r);

    desenhar_botao(r, novo, ESTILO_NORMAL, mouse_sobre(e, novo));
    if (e->existe_jogo_salvo)
        desenhar_botao(r, cont, ESTILO_NORMAL, mouse_sobre(e, cont));
    else
        desenhar_botao(r, cont, ESTILO_DESABILITADO, false);
    desenhar_botao(r, sair, ESTILO_PERIGO, mouse_sobre(e, sair));

    /* quadro da direita: com jogo salvo mostra o baralho; sem jogo salvo, o titulo */
    desenhar_painel(painel);
    if (e->existe_jogo_salvo) {
        Grade g = criar_grade(painel, e->jogo.qtd, MARGEM_GRADE, ESPACO_GRADE);
        for (int i = 0; i < e->jogo.qtd; i++) {
            if (!e->jogo.cartas[i].encontrada)
                desenhar_carta_verso(r, retangulo_carta(&g, i), false);
        }
    } else {
        desenhar_titulo_no_painel(r, painel);
    }
}

static void desenhar_novo_jogo(const Recursos *r, const Estado *e)
{
    Botao comecar = botao_comecar();
    Botao painel = painel_previa_novo_jogo();
    float altura_texto = (float)al_get_font_line_height(r->fonte_texto);

    desenhar_fundo(r);

    desenhar_texto_contorno(r->fonte_texto, al_map_rgb(255, 255, 255), al_map_rgb(20, 20, 80),
                            0.035f * LARGURA, 0.087f * ALTURA - altura_texto / 2.0f,
                            ALLEGRO_ALIGN_LEFT, "Quantidade de cartas", 2);

    for (int i = 0; i < 3; i++) {
        Botao op = botao_opcao_cartas(i);
        EstiloBotao estilo = (e->qtd_cartas == OPCOES_CARTAS[i]) ? ESTILO_SELECIONADO : ESTILO_NORMAL;
        desenhar_botao(r, op, estilo, mouse_sobre(e, op));
    }
    desenhar_botao(r, comecar, ESTILO_NORMAL, mouse_sobre(e, comecar));

    /* previa do baralho com a quantidade escolhida */
    desenhar_painel(painel);
    Grade g = criar_grade(painel, e->qtd_cartas, MARGEM_GRADE, ESPACO_GRADE);
    for (int i = 0; i < e->qtd_cartas; i++)
        desenhar_carta_verso(r, retangulo_carta(&g, i), false);
}

static void desenhar_jogo_andamento(const Recursos *r, const Estado *e)
{
    Botao painel = painel_tabuleiro();
    Botao sair = botao_sair_partida(), concluir = botao_concluir_teste();
    Grade g = criar_grade(painel, e->jogo.qtd, MARGEM_GRADE, ESPACO_GRADE);
    char texto[48];

    desenhar_fundo(r);

    /* pontuacao no topo */
    snprintf(texto, sizeof(texto), "Pontuação: %d", e->jogo.pontos);
    desenhar_texto_contorno(r->fonte_botao, al_map_rgb(255, 255, 255), al_map_rgb(20, 20, 80),
                            LARGURA / 2.0f,
                            0.052f * ALTURA - al_get_font_line_height(r->fonte_botao) / 2.0f,
                            ALLEGRO_ALIGN_CENTRE, texto, 2);

    /* MEMORY / MANIA nas laterais */
    desenhar_palavra_vertical(r, "MEMORY", 0.108f * LARGURA, 0.217f * ALTURA, 0.119f * ALTURA);
    desenhar_palavra_vertical(r, "MANIA",  0.872f * LARGURA, 0.243f * ALTURA, 0.119f * ALTURA);

    /* tabuleiro: cartas encontradas somem, deixando "buracos" como no rascunho */
    desenhar_painel(painel);
    for (int i = 0; i < e->jogo.qtd; i++) {
        const Carta *c = &e->jogo.cartas[i];
        Botao rect = retangulo_carta(&g, i);

        if (c->encontrada) continue;
        if (c->virada)
            desenhar_carta_frente(r, rect, c->id);
        else
            desenhar_carta_verso(r, rect, mouse_sobre(e, rect));
    }

    desenhar_botao(r, sair, ESTILO_PERIGO, mouse_sobre(e, sair));
    desenhar_botao(r, concluir, ESTILO_NORMAL, mouse_sobre(e, concluir));
}

static void desenhar_jogo_concluido(const Recursos *r, const Estado *e)
{
    Botao painel = painel_titulo_concluido();
    Botao caixa = caixa_pontuacao_final();
    Botao novamente = botao_jogar_novamente(), voltar = botao_voltar_menu(), sair = botao_sair_concluido();
    char pontos[16];
    float centro_x = caixa.x + caixa.w / 2.0f;

    desenhar_fundo(r);

    /* titulo na diagonal (lado esquerdo) */
    desenhar_painel(painel);
    desenhar_titulo_no_painel(r, painel);

    /* pontuacao final */
    desenhar_texto_contorno(r->fonte_botao, al_map_rgb(255, 255, 255), al_map_rgb(20, 20, 80),
                            centro_x, 0.078f * ALTURA - al_get_font_line_height(r->fonte_botao) / 2.0f,
                            ALLEGRO_ALIGN_CENTRE, "Pontuação Final:", 2);

    snprintf(pontos, sizeof(pontos), "%d", e->pontuacao_final);
    caixa.texto = pontos;
    desenhar_botao(r, caixa, ESTILO_NORMAL, false);

    desenhar_texto_contorno(r->fonte_media, al_map_rgb(255, 130, 235), al_map_rgb(20, 20, 80),
                            caixa.x + caixa.w + 0.028f * LARGURA,
                            caixa.y + caixa.h / 2.0f - al_get_font_line_height(r->fonte_media) / 2.0f,
                            ALLEGRO_ALIGN_CENTRE, "!", 2);

    /* botoes */
    desenhar_botao(r, novamente, ESTILO_NORMAL, mouse_sobre(e, novamente));
    desenhar_botao(r, voltar, ESTILO_NORMAL, mouse_sobre(e, voltar));
    desenhar_botao(r, sair, ESTILO_PERIGO, mouse_sobre(e, sair));
}

/* ------------------------------------------------------------------ */
/* Tratamento de cliques                                               */
/* ------------------------------------------------------------------ */

static void clique_menu(Estado *e)
{
    if (mouse_sobre(e, botao_novo_jogo())) {
        e->tela = TELA_NOVO_JOGO;
    } else if (e->existe_jogo_salvo && mouse_sobre(e, botao_continuar())) {
        e->tela = TELA_JOGO;    /* volta para a partida guardada */
    } else if (mouse_sobre(e, botao_sair_menu())) {
        e->tela = TELA_SAIR;
    }
}

static void clique_novo_jogo(Estado *e)
{
    for (int i = 0; i < 3; i++) {
        if (mouse_sobre(e, botao_opcao_cartas(i)))
            e->qtd_cartas = OPCOES_CARTAS[i];
    }
    if (mouse_sobre(e, botao_comecar())) {
        jogo_iniciar(&e->jogo, e->qtd_cartas, e->animais_disponiveis);   /* substitui qualquer jogo salvo */
        e->existe_jogo_salvo = false;
        e->tela = TELA_JOGO;
    }
}

static void clique_jogo(Estado *e)
{
    Grade g = criar_grade(painel_tabuleiro(), e->jogo.qtd, MARGEM_GRADE, ESPACO_GRADE);

    if (mouse_sobre(e, botao_sair_partida())) {
        salvar_e_voltar_ao_menu(e);
        return;
    }
    if (mouse_sobre(e, botao_concluir_teste())) {
        finalizar_partida(e);
        return;
    }
    for (int i = 0; i < e->jogo.qtd; i++) {
        if (!e->jogo.cartas[i].encontrada && mouse_sobre(e, retangulo_carta(&g, i))) {
            jogo_clicar_carta(&e->jogo, i);
            break;
        }
    }
}

static void clique_concluido(Estado *e)
{
    if (mouse_sobre(e, botao_jogar_novamente()))
        e->tela = TELA_NOVO_JOGO;
    else if (mouse_sobre(e, botao_voltar_menu()))
        e->tela = TELA_MENU;
    else if (mouse_sobre(e, botao_sair_concluido()))
        e->tela = TELA_SAIR;
}

/* ------------------------------------------------------------------ */
/* Programa principal                                                  */
/* ------------------------------------------------------------------ */

int main(void)
{
    Recursos rec = { 0 };
    Estado estado = { .tela = TELA_MENU, .qtd_cartas = 18 };   /* 18 cartas pre-selecionadas */
    bool redesenhar = false;

    srand((unsigned)time(NULL));

    if (!inicializar(&rec)) {
        finalizar(&rec);
        return 1;
    }
    estado.animais_disponiveis = rec.qtd_animais;

    while (estado.tela != TELA_SAIR) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(rec.fila, &ev);

        switch (ev.type) {
        case ALLEGRO_EVENT_DISPLAY_CLOSE:
            estado.tela = TELA_SAIR;
            break;

        case ALLEGRO_EVENT_MOUSE_AXES:
            estado.mouse_x = (float)ev.mouse.x;
            estado.mouse_y = (float)ev.mouse.y;
            break;

        case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
            if (ev.mouse.button == 1) {
                estado.mouse_x = (float)ev.mouse.x;
                estado.mouse_y = (float)ev.mouse.y;
                switch (estado.tela) {
                case TELA_MENU:       clique_menu(&estado);       break;
                case TELA_NOVO_JOGO:  clique_novo_jogo(&estado);  break;
                case TELA_JOGO:       clique_jogo(&estado);       break;
                case TELA_CONCLUIDO:  clique_concluido(&estado);  break;
                default: break;
                }
            }
            break;

        case ALLEGRO_EVENT_KEY_DOWN:
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                if (estado.tela == TELA_JOGO)
                    salvar_e_voltar_ao_menu(&estado);
                else if (estado.tela == TELA_NOVO_JOGO || estado.tela == TELA_CONCLUIDO)
                    estado.tela = TELA_MENU;
            }
            break;

        case ALLEGRO_EVENT_TIMER:
            if (estado.tela == TELA_JOGO) {
                jogo_atualizar(&estado.jogo);
                if (jogo_concluido(&estado.jogo))
                    finalizar_partida(&estado);
            }
            redesenhar = true;
            break;
        }

        if (redesenhar && al_is_event_queue_empty(rec.fila) && estado.tela != TELA_SAIR) {
            redesenhar = false;

            switch (estado.tela) {
            case TELA_MENU:       desenhar_menu(&rec, &estado);            break;
            case TELA_NOVO_JOGO:  desenhar_novo_jogo(&rec, &estado);       break;
            case TELA_JOGO:       desenhar_jogo_andamento(&rec, &estado);  break;
            case TELA_CONCLUIDO:  desenhar_jogo_concluido(&rec, &estado);  break;
            default: break;
            }
            al_flip_display();
        }
    }

    finalizar(&rec);
    return 0;
}