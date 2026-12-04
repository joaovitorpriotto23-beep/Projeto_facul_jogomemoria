#include<stdio.h>
#include<stdlib.h>
//o jogo deve possuir struct e alocação de memoria e ponteiros e dinamico e normal

typedef struct {
    int valor;
    int cartas[9];
    char nome_carrega;
    int valor_escolha;
    
}JogoMemory;

Void executarprintf(JogoMemory){
    printf("Ja possui dados salvos");
    
}
int main(){
    char nome_carrega1 = (char)malloc(50);
    FILE*arquivosave = fopen("(nome_carrega1).txt", "r");
    if(arquivosave!=NULL){
        executarprintf();
    }
    switch (valor_escolh1a){
     case '1':
        FILE*arquivosave = fopen("")
}}
