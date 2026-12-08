#ifndef JOGO_INTERFACE_H
#define JOGO_INTERFACE_H

Botao botao_novo_jogo();
Botao botao_continuar();
Botao botao_sair();
Botao botao_opcao_cartas(int indice);
Botao botao_comecar();
Botao painel_cartas();

ALLEGRO_COLOR criar_cor(int r, int g, int b, int a);
bool mouse_sobre(const Estado *e, Botao b);
ALLEGRO_FONT *carregar_fonte(int tamanho);

void finalizar(Recursos *r);
bool inicializar(Recursos *r);

void desenhar_fundo(const Recursos *r);
void desenhar_texto_contorno(ALLEGRO_FONT *fonte, ALLEGRO_COLOR texto, ALLEGRO_COLOR contorno, float x, float y, int flags, const char *s, int espessura);
void desenhar_linha_tracejada(float x1, float y1, float x2, float y2, ALLEGRO_COLOR cor, float espessura);
void desenhar_botao(const Recursos *r, Botao b, EstiloBotao estilo, bool hover);
void desenhar_titulo(const Recursos *r);
void desenhar_menu(const Recursos *r, const Estado *e);
void desenhar_previa_cartas(const Estado *e);
void desenhar_novo_jogo(const Recursos *r, const Estado *e);
void desenhar_tela_jogo(const Recursos *r, const Estado *e);

void clique_menu(Estado *e);
void clique_novo_jogo(Estado *e);

#endif