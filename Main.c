#include<stdio.h>
#include<stdlib.h>
#include "interface/interface.h"
#include "software/software.h"
//o jogo deve possuir struct e alocação de memoria e ponteiros e dinamico e normal


int main(void)
{
    Recursos rec = { 0 };
    Estado estado = { TELA_MENU, 18, false, 0, 0 };   /* 18 cartas pre-selecionadas */
    bool redesenhar = false;

    if (!inicializar(&rec)) {
        finalizar(&rec);
        return 1;
    }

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
                if (estado.tela == TELA_MENU)            clique_menu(&estado);
                else if (estado.tela == TELA_NOVO_JOGO)  clique_novo_jogo(&estado);
            }
            break;

        case ALLEGRO_EVENT_KEY_DOWN:
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                if (estado.tela == TELA_NOVO_JOGO) estado.tela = TELA_MENU;
                else if (estado.tela == TELA_JOGO) estado.tela = TELA_MENU;
            }
            break;

        case ALLEGRO_EVENT_TIMER:
            redesenhar = true;
            break;
        }

        if (redesenhar && al_is_event_queue_empty(rec.fila) && estado.tela != TELA_SAIR) {
            redesenhar = false;

            switch (estado.tela) {
            case TELA_MENU:       desenhar_menu(&rec, &estado);       break;
            case TELA_NOVO_JOGO:  desenhar_novo_jogo(&rec, &estado);  break;
            case TELA_JOGO:       desenhar_tela_jogo(&rec, &estado);  break;
            default: break;
            }
            al_flip_display();
        }
    }

    finalizar(&rec);
    return 0;
}