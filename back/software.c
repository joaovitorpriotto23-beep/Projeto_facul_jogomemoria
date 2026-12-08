#include <stdio.h>
#include <stdlib.h>
#include "software.h"

static bool qtd_valida(int qtd)
{
    return qtd == 18 || qtd == 20 || qtd == 22;
}

void liberar_jogo(Jogo *j)
{
    free(j->cartas);
    *j = (Jogo){ 0 };
    j->primeira = j->segunda = -1;
}

/* Fisher-Yates usando ponteiros */
static void embaralhar(int *v, int n)
{
    for (int i = n - 1; i > 0; i--) {
        int k = rand() % (i + 1);
        int tmp = *(v + i);
        *(v + i) = *(v + k);
        *(v + k) = tmp;
    }
}

bool iniciar_jogo(Jogo *j, int qtd)
{
    int animais[NUM_ANIMAIS];     /* vetores normais (estaticos) */
    int baralho[MAX_CARTAS];

    if (!qtd_valida(qtd)) return false;
    Carta *novas = calloc(qtd, sizeof *novas);
    if (!novas) return false;

    for (int i = 0; i < NUM_ANIMAIS; i++) animais[i] = i;
    embaralhar(animais, NUM_ANIMAIS);                 /* sorteia quais animais entram */
    for (int i = 0; i < qtd; i++) baralho[i] = animais[i / 2];
    embaralhar(baralho, qtd);
    for (int i = 0; i < qtd; i++) novas[i].animal = baralho[i];

    liberar_jogo(j);
    j->cartas = novas;
    j->qtd = qtd;
    return true;
}

void escolher_carta(Jogo *j, int indice)
{
    if (!j->cartas || indice < 0 || indice >= j->qtd) return;
    if (j->segunda != -1) return;                     /* aguardando desvirar */

    Carta *c = &j->cartas[indice];
    if (c->virada || c->encontrada) return;
    c->virada = true;

    if (j->primeira == -1) {
        j->primeira = indice;
        return;
    }

    j->tentativas++;
    Carta *p = &j->cartas[j->primeira];
    if (p->animal == c->animal) {
        p->encontrada = c->encontrada = true;
        j->pares++;
        j->primeira = -1;
    } else {
        j->segunda = indice;
        j->espera = TEMPO_ESPERA;
    }
}

void atualizar_jogo(Jogo *j, double dt)
{
    if (!j->cartas || j->segunda == -1) return;
    j->espera -= dt;
    if (j->espera <= 0) {
        j->cartas[j->primeira].virada = false;
        j->cartas[j->segunda].virada = false;
        j->primeira = j->segunda = -1;
    }
}

bool jogo_terminado(const Jogo *j)
{
    return j->cartas && j->pares == j->qtd / 2;
}

/* 100 por par, menos 10 por erro, nunca negativo */
int obter_pontuacao(const Jogo *j)
{
    int pontos = 100 * j->pares - 10 * (j->tentativas - j->pares);
    return pontos > 0 ? pontos : 0;
}

bool salvar_jogo(const Jogo *j)
{
    if (!j->cartas || jogo_terminado(j)) return false;

    FILE *f = fopen(ARQUIVO_SAVE ".tmp", "w");
    if (!f) return false;

    /* par errado ainda aberto e salvo ja desvirado */
    int primeira = (j->segunda == -1) ? j->primeira : -1;
    fprintf(f, "MEMORIA1 %d %d %d\n", j->qtd, j->tentativas, primeira);
    for (int i = 0; i < j->qtd; i++)
        fprintf(f, "%d %d\n", j->cartas[i].animal, (int)j->cartas[i].encontrada);

    bool ok = !ferror(f);
    if (fclose(f) != 0) ok = false;
    if (!ok) return false;

    remove(ARQUIVO_SAVE);                             /* no Windows, rename nao sobrescreve */
    return rename(ARQUIVO_SAVE ".tmp", ARQUIVO_SAVE) == 0;
}

/* Le e valida o arquivo; so altera *j se tudo estiver correto */
bool carregar_jogo(Jogo *j)
{
    FILE *f = fopen(ARQUIVO_SAVE, "r");
    if (!f) return false;

    Jogo lido = { 0 };
    int total[NUM_ANIMAIS] = { 0 }, achadas[NUM_ANIMAIS] = { 0 };
    bool ok = fscanf(f, "MEMORIA1 %d %d %d", &lido.qtd, &lido.tentativas, &lido.primeira) == 3
              && qtd_valida(lido.qtd) && lido.tentativas >= 0
              && lido.primeira >= -1 && lido.primeira < lido.qtd;
    lido.segunda = -1;

    if (ok) ok = (lido.cartas = calloc(lido.qtd, sizeof *lido.cartas)) != NULL;

    for (int i = 0; ok && i < lido.qtd; i++) {
        int animal, achada;
        ok = fscanf(f, "%d %d", &animal, &achada) == 2
             && animal >= 0 && animal < NUM_ANIMAIS && (achada == 0 || achada == 1);
        if (!ok) break;
        lido.cartas[i] = (Carta){ animal, achada == 1, achada == 1 };
        total[animal]++;
        achadas[animal] += achada;
    }
    fclose(f);

    for (int a = 0; ok && a < NUM_ANIMAIS; a++) {
        ok = (total[a] == 0 || total[a] == 2) && (achadas[a] == 0 || achadas[a] == 2);
        lido.pares += achadas[a] / 2;
    }
    if (ok && lido.primeira != -1) {
        ok = !lido.cartas[lido.primeira].encontrada;
        if (ok) lido.cartas[lido.primeira].virada = true;
    }
    if (ok) ok = lido.pares < lido.qtd / 2 && lido.tentativas >= lido.pares;

    if (!ok) {
        free(lido.cartas);
        return false;
    }
    liberar_jogo(j);
    *j = lido;
    return true;
}

bool existe_jogo_salvo(void)
{
    Jogo teste = { 0 };
    bool ok = carregar_jogo(&teste);
    liberar_jogo(&teste);
    return ok;
}

void apagar_jogo_salvo(void)
{
    remove(ARQUIVO_SAVE);
}
