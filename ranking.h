#ifndef RANKING_H
#define RANKING_H

#define MAX_RANKING 10
#define TAM_NOME 50

typedef struct Jogador {
    char nome[TAM_NOME];
    int tempo;
    struct Jogador *next;
} Jogador;

// cada nível tem o seu ranking (1 = facil, 2 = normal, 3 = dificil, 4 = extremo)
const char* arquivo_do_nivel(int nivel);
const char* nome_do_nivel(int nivel);

Jogador* carregar_ranking(int nivel);
void inserir_ordenado(Jogador **lista, const char *nome, int tempo);
void salvar_ranking(Jogador *lista, int nivel);
void liberar_ranking(Jogador **lista);
void exibir_ranking(int nivel);
void registrar_no_ranking(int nivel, const char *nome, int tempo);

#endif