#include<stdio.h>
#include<stdbool.h>
#include "sofware.h"

typedef struct{
    int valor_cartas[19] = [1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9];
    bool cartas_desviradas = false;
    bool cartas_viradas = false;
    char nome_arquivo [50];
    int encontrada;
}Jogador_Cartas;

void Inicia_soft(Jogador_Cartas){
    FILE*arquivo_jogost = fgets("front/jogointerface.c", 'r');
    switch(arquivo_jogost){
        case ''
    }
}
int Escolha_player(){}
int Comparar_escolhac(){}
int Obter_pontuacao(){}