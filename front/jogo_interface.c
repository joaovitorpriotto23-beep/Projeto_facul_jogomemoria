/*
 * Memory Mania - Menu Inicial e tela de Novo Jogo (Allegro 5)
 *
 * Arquivos necessarios na MESMA pasta do programa:
 *   - fundo.png  (imagem de fundo)
 *   - fonte.ttf  (opcional: se nao existir, usa uma fonte do Windows)
 */

#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include"interface.h"
/* ------------------------------------------------------------------ */
/* Configuracoes gerais                                                */
/* ------------------------------------------------------------------ */

#define LARGURA 1120            /* proporcao 16:10, igual a imagem de fundo */
#define ALTURA   700
#define FPS       60.0
#define ARQUIVO_FUNDO "fundo.png"
#define ARQUIVO_FONTE "fonte.ttf"

#define COLUNAS_CARTAS 4

/* ------------------------------------------------------------------ */
/* Tipos                                                               */
/* ------------------------------------------------------------------ */

static const int OPCOES_CARTAS[3] = { 18, 20, 22 };

/* ------------------------------------------------------------------ */
/* Posicoes dos botoes (proporcoes tiradas do rascunho)                */
/* ------------------------------------------------------------------ */

/* Menu inicial */
static Botao botao_novo_jogo(void)
{
    Botao b = { 0.04f * LARGURA, 0.100f * ALTURA, 0.33f * LARGURA, 0.09f * ALTURA, "Novo Jogo" };
    return b;
}

static Botao botao_continuar(void)
{
    Botao b = { 0.04f * LARGURA, 0.243f * ALTURA, 0.33f * LARGURA, 0.09f * ALTURA, "Continuar" };
    return b;
}

static Botao botao_sair(void)
{
    Botao b = { 0.04f * LARGURA, 0.824f * ALTURA, 0.33f * LARGURA, 0.09f * ALTURA, "Sair do jogo" };
    return b;
}

/* Tela de novo jogo */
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

/* Painel onde aparecem as cartas (lado direito) */
static Botao painel_cartas(void)
{
    Botao b = { 0.418f * LARGURA, 0.059f * ALTURA, 0.465f * LARGURA, 0.868f * ALTURA, "" };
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
/* Inicializacao e finalizacao                                         */
/* ------------------------------------------------------------------ */

void finalizar(Recursos *r)
{
    if (r->fonte_titulo) al_destroy_font(r->fonte_titulo);
    if (r->fonte_botao)  al_destroy_font(r->fonte_botao);
    if (r->fonte_texto)  al_destroy_font(r->fonte_texto);
    if (r->fundo)        al_destroy_bitmap(r->fundo);
    if (r->estrela)      al_destroy_bitmap(r->estrela);
    for (int i = 0; i < NUM_ANIMAIS; i++)
        if (r->animais[i]) al_destroy_bitmap(r->animais[i]);
    if (r->timer)        al_destroy_timer(r->timer);
    if (r->fila)         al_destroy_event_queue(r->fila);
    if (r->janela)       al_destroy_display(r->janela);
}

bool inicializar(Recursos *r)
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

    static const char *arquivos[NUM_ANIMAIS] = {
        "cachorro.png", "camelo.png", "coruja.png", "esquilo.png", "gato.png", "guaxinim.png",
        "mico.png", "ovelha.png", "quati.png", "sapo.png", "tigre.png", "vaca.png"
    };
    for (int i = 0; i < NUM_ANIMAIS; i++) {
        r->animais[i] = al_load_bitmap(arquivos[i]);
        if (!r->animais[i]) {
            fprintf(stderr, "Erro: nao achei '%s'.\n", arquivos[i]);
            return false;
        }
    }
    r->estrela = al_load_bitmap("estrela.png");

    r->fonte_titulo = carregar_fonte((int)(0.12f * ALTURA));
    r->fonte_botao  = carregar_fonte((int)(0.045f * ALTURA));
    r->fonte_texto  = carregar_fonte((int)(0.040f * ALTURA));

    al_start_timer(r->timer);
    return true;
}

/* ------------------------------------------------------------------ */
/* Funcoes de desenho                                                  */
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

    float ty = b.y + (b.h - al_get_font_line_height(r->fonte_botao)) / 2.0f;
    al_draw_text(r->fonte_botao, texto, b.x + b.w / 2.0f, ty, ALLEGRO_ALIGN_CENTRE, b.texto);
}

/* Titulo "Memory Mania" inclinado, no lado direito do menu */
static void desenhar_titulo(const Recursos *r)
{
    ALLEGRO_TRANSFORM t;
    float altura_linha = (float)al_get_font_line_height(r->fonte_titulo);

    al_identity_transform(&t);
    al_rotate_transform(&t, -0.17f);                         /* inclina para cima */
    al_translate_transform(&t, 0.70f * LARGURA, 0.44f * ALTURA);
    al_use_transform(&t);

    desenhar_texto_contorno(r->fonte_titulo,
                            al_map_rgb(255, 130, 235), al_map_rgb(20, 20, 80),
                            0, -altura_linha / 2.0f, ALLEGRO_ALIGN_CENTRE, "Memory Mania", 3);

    al_identity_transform(&t);                               /* volta ao normal */
    al_use_transform(&t);
}

void desenhar_menu(const Recursos *r, const Estado *e)
{
    Botao novo = botao_novo_jogo(), cont = botao_continuar(), sair = botao_sair();

    desenhar_fundo(r);

    desenhar_botao(r, novo, ESTILO_NORMAL, mouse_sobre(e, novo));
    if (e->existe_jogo_salvo)
        desenhar_botao(r, cont, ESTILO_NORMAL, mouse_sobre(e, cont));
    else
        desenhar_botao(r, cont, ESTILO_DESABILITADO, false);  /* tracejado, como no rascunho */
    desenhar_botao(r, sair, ESTILO_PERIGO, mouse_sobre(e, sair));

    desenhar_titulo(r);
}

/* Mostra uma previa das cartas: 4 colunas, ultima fileira centralizada */
static void desenhar_previa_cartas(const Estado *e)
{
    Botao painel = painel_cartas();
    const float margem = 24.0f, espaco = 16.0f, proporcao = 0.8f;  /* largura / altura */
    int qtd = e->qtd_cartas;
    int linhas = (qtd + COLUNAS_CARTAS - 1) / COLUNAS_CARTAS;

    /* fundo do painel */
    al_draw_filled_rounded_rectangle(painel.x, painel.y, painel.x + painel.w, painel.y + painel.h,
                                     18, 18, criar_cor(10, 20, 70, 190));
    al_draw_rounded_rectangle(painel.x, painel.y, painel.x + painel.w, painel.y + painel.h,
                              18, 18, criar_cor(90, 200, 255, 255), 3.0f);

    /* tamanho das cartas: o maior que cabe no painel */
    float area_w = painel.w - 2 * margem;
    float area_h = painel.h - 2 * margem;
    float larg_max_por_largura = (area_w - (COLUNAS_CARTAS - 1) * espaco) / COLUNAS_CARTAS;
    float alt_max_por_altura = (area_h - (linhas - 1) * espaco) / linhas;
    float carta_w = alt_max_por_altura * proporcao;
    if (carta_w > larg_max_por_largura) carta_w = larg_max_por_largura;
    float carta_h = carta_w / proporcao;

    float altura_total = linhas * carta_h + (linhas - 1) * espaco;
    float y0 = painel.y + (painel.h - altura_total) / 2.0f;

    for (int linha = 0; linha < linhas; linha++) {
        int na_linha = (linha == linhas - 1) ? qtd - COLUNAS_CARTAS * (linhas - 1) : COLUNAS_CARTAS;
        float largura_linha = na_linha * carta_w + (na_linha - 1) * espaco;
        float x0 = painel.x + (painel.w - largura_linha) / 2.0f;   /* centraliza a linha */
        float y = y0 + linha * (carta_h + espaco);

        for (int col = 0; col < na_linha; col++) {
            float x = x0 + col * (carta_w + espaco);
            al_draw_filled_rounded_rectangle(x, y, x + carta_w, y + carta_h, 8, 8,
                                             criar_cor(95, 70, 200, 255));
            al_draw_rounded_rectangle(x, y, x + carta_w, y + carta_h, 8, 8,
                                      criar_cor(255, 105, 220, 255), 2.5f);
            al_draw_rounded_rectangle(x + 7, y + 7, x + carta_w - 7, y + carta_h - 7, 5, 5,
                                      criar_cor(150, 220, 255, 200), 1.5f);
        }
    }
}

void desenhar_novo_jogo(const Recursos *r, const Estado *e)
{
    Botao comecar = botao_comecar();
    float altura_texto = (float)al_get_font_line_height(r->fonte_texto);

    desenhar_fundo(r);

    /* titulo da secao */
    desenhar_texto_contorno(r->fonte_texto, al_map_rgb(255, 255, 255), al_map_rgb(20, 20, 80),
                            0.035f * LARGURA, 0.087f * ALTURA - altura_texto / 2.0f,
                            ALLEGRO_ALIGN_LEFT, "Quantidade de cartas", 2);

    /* opcoes 18 / 20 / 22 */
    for (int i = 0; i < 3; i++) {
        Botao op = botao_opcao_cartas(i);
        EstiloBotao estilo = (e->qtd_cartas == OPCOES_CARTAS[i]) ? ESTILO_SELECIONADO : ESTILO_NORMAL;
        desenhar_botao(r, op, estilo, mouse_sobre(e, op));
    }

    desenhar_botao(r, comecar, ESTILO_NORMAL, mouse_sobre(e, comecar));
    desenhar_previa_cartas(e);
}

/* ------------------------------------------------------------------ */
/* Tela do jogo                                                        */
/* ------------------------------------------------------------------ */

#define COLUNAS_JOGO 6

static Botao botao_menu_jogo(void)
{
    Botao b = { 20, ALTURA - 70, 200, 52, "Menu (ESC)" };
    return b;
}

static Botao botao_salvar(void)
{
    Botao b = { LARGURA - 220, ALTURA - 70, 200, 52, "Salvar (S)" };
    return b;
}

/* Mesma conta usada para desenhar e para detectar o clique */
static Botao retangulo_carta(int qtd, int i)
{
    const float w = 112, h = 134, vao = 12;
    int linhas = (qtd + COLUNAS_JOGO - 1) / COLUNAS_JOGO;
    int linha = i / COLUNAS_JOGO;
    int na_linha = (linha == linhas - 1) ? qtd - linha * COLUNAS_JOGO : COLUNAS_JOGO;
    float x0 = (LARGURA - (na_linha * w + (na_linha - 1) * vao)) / 2;
    float y0 = 70 + (540 - (linhas * h + (linhas - 1) * vao)) / 2;
    Botao b = { x0 + (i % COLUNAS_JOGO) * (w + vao), y0 + linha * (h + vao), w, h, "" };
    return b;
}

static void desenhar_carta(const Recursos *r, const Carta *c, Botao b, bool hover)
{
    bool aberta = c->virada || c->encontrada;
    ALLEGRO_COLOR fundo = aberta ? al_map_rgb(245, 240, 255) : al_map_rgb(95, 70, 200);
    ALLEGRO_COLOR borda = c->encontrada ? al_map_rgb(80, 230, 140)
                        : hover ? al_map_rgb(255, 255, 255) : al_map_rgb(255, 105, 220);

    al_draw_filled_rounded_rectangle(b.x, b.y, b.x + b.w, b.y + b.h, 8, 8, fundo);
    al_draw_rounded_rectangle(b.x, b.y, b.x + b.w, b.y + b.h, 8, 8, borda, 3);

    if (aberta) {
        ALLEGRO_BITMAP *img = r->animais[c->animal];
        float iw = al_get_bitmap_width(img), ih = al_get_bitmap_height(img);
        float escala = fminf((b.w - 10) / iw, (b.h - 10) / ih);   /* mantem a proporcao */
        al_draw_scaled_bitmap(img, 0, 0, iw, ih,
                              b.x + (b.w - iw * escala) / 2, b.y + (b.h - ih * escala) / 2,
                              iw * escala, ih * escala, 0);
    } else if (r->estrela) {
        al_draw_scaled_bitmap(r->estrela, 0, 0, al_get_bitmap_width(r->estrela),
                              al_get_bitmap_height(r->estrela),
                              b.x + b.w / 2 - 32, b.y + b.h / 2 - 32, 64, 64, 0);
    }
}

void desenhar_tela_jogo(const Recursos *r, const Estado *e, const Jogo *j)
{
    char msg[96];
    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255), sombra = al_map_rgb(20, 20, 80);
    Botao menu = botao_menu_jogo(), salvar = botao_salvar();

    desenhar_fundo(r);
    snprintf(msg, sizeof(msg), "Pares: %d/%d    Tentativas: %d    Pontos: %d",
             j->pares, j->qtd / 2, j->tentativas, obter_pontuacao(j));
    desenhar_texto_contorno(r->fonte_botao, branco, sombra, LARGURA / 2.0f, 20,
                            ALLEGRO_ALIGN_CENTRE, msg, 2);

    for (int i = 0; i < j->qtd; i++) {
        Botao b = retangulo_carta(j->qtd, i);
        desenhar_carta(r, &j->cartas[i], b, mouse_sobre(e, b));
    }

    desenhar_botao(r, menu, ESTILO_NORMAL, mouse_sobre(e, menu));
    if (!jogo_terminado(j))
        desenhar_botao(r, salvar, ESTILO_NORMAL, mouse_sobre(e, salvar));

    const char *rodape = jogo_terminado(j) ? "Parabéns, você venceu!"
                       : e->tempo_aviso > 0 ? e->aviso : NULL;
    if (rodape)
        desenhar_texto_contorno(r->fonte_botao, branco, sombra, LARGURA / 2.0f, ALTURA - 58,
                                ALLEGRO_ALIGN_CENTRE, rodape, 2);
}

AcaoJogo clique_jogo(const Estado *e, const Jogo *j, int *carta)
{
    if (mouse_sobre(e, botao_menu_jogo())) return ACAO_MENU;
    if (mouse_sobre(e, botao_salvar()))    return ACAO_SALVAR;
    for (int i = 0; i < j->qtd; i++) {
        if (mouse_sobre(e, retangulo_carta(j->qtd, i))) {
            *carta = i;
            return ACAO_CARTA;
        }
    }
    return ACAO_NADA;
}

/* ------------------------------------------------------------------ */
/* Tratamento de cliques                                               */
/* ------------------------------------------------------------------ */

void clique_menu(Estado *e)
{
    if (mouse_sobre(e, botao_novo_jogo())) {
        e->tela = TELA_NOVO_JOGO;
    } else if (e->existe_jogo_salvo && mouse_sobre(e, botao_continuar())) {
        e->tela = TELA_JOGO;   /* o Main carrega o save */
    } else if (mouse_sobre(e, botao_sair())) {
        e->tela = TELA_SAIR;
    }
}

void clique_novo_jogo(Estado *e)
{
    for (int i = 0; i < 3; i++) {
        if (mouse_sobre(e, botao_opcao_cartas(i)))
            e->qtd_cartas = OPCOES_CARTAS[i];
    }
    if (mouse_sobre(e, botao_comecar()))
        e->tela = TELA_JOGO;   /* o Main cria o jogo */
}

