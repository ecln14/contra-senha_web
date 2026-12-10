#ifndef INTERFACE_H
#define INTERFACE_H

// ============================================================
//  interface.h — componentes visuais do ContraSenha (Raylib)
//  Aqui ficam: cores, fontes, texto com quebra de linha,
//  botões, caixas, sombras, o foguete e as explosões.
//  A LÓGICA do jogo continua em jogo.c, regras.c, matriz.c
//  e ranking.c — este arquivo só DESENHA.
// ============================================================

#include "raylib.h"

// Tamanho "virtual" da tela. Tudo é desenhado como se a janela
// tivesse 1600x900 e depois é escalado para o tamanho real.
#define LARGURA_VIRTUAL 1600
#define ALTURA_VIRTUAL  900

// ---------- Paleta (tirada das telas de referência) ----------
#define COR_TEXTO        (Color){  47,  90,  78, 255 }  // verde escuro dos textos
#define COR_VERDE_CLARO  (Color){ 201, 233, 220, 255 }  // cabeçalho e corpo das regras
#define COR_VERDE_MEDIO  (Color){ 148, 195, 177, 255 }  // botão e topo das regras
#define COR_VERDE_HOVER  (Color){ 126, 178, 158, 255 }  // botão com o mouse em cima
#define COR_CINZA        (Color){ 216, 216, 216, 255 }  // caixa de digitar a senha
#define COR_PLACEHOLDER  (Color){ 140, 160, 154, 255 }  // texto de dica dentro da caixa
#define COR_FUNDO        (Color){ 255, 255, 255, 255 }
#define COR_CHAMA        (Color){ 244, 162,  97, 255 }  // fogo do foguete / explosão

// ---------- Fontes Poppins ----------
typedef enum { FONTE_REGULAR = 0, FONTE_MEDIA, FONTE_SEMIBOLD, FONTE_NEGRITO, TOTAL_FONTES } TipoFonte;

void carregar_fontes(void);
void descarregar_fontes(void);
Font fonte(TipoFonte tipo);

// ---------- Texto ----------
typedef enum { ALINHAR_ESQUERDA = 0, ALINHAR_CENTRO } Alinhamento;

void desenhar_texto(TipoFonte tipo, const char *texto, float x, float y, float tamanho, Color cor);
float largura_texto(TipoFonte tipo, const char *texto, float tamanho);
float y_centralizado(float centro_y, float tamanho);

// Texto com quebra de linha automática. Trechos entre **asteriscos** ficam em negrito.
// limite_letras: quantas letras mostrar (efeito máquina de escrever). Use -1 para todas.
// Retorna a altura total ocupada. Se total_letras != NULL, devolve o nº total de letras.
float desenhar_texto_rico(const char *markup, float x, float y, float largura_max,
                          float tamanho, Alinhamento alinhamento, Color cor,
                          int limite_letras, int *total_letras, TipoFonte fonte_base);

// ---------- Formas ----------
void desenhar_sombra(Rectangle r, float arredondamento, float espalhamento, float deslocamento_y, int opacidade);
void desenhar_retangulo_arredondado(Rectangle r, float raio, Color cor);
// Botão arredondado. Retorna 1 se foi clicado neste frame.
int botao(Rectangle r, const char *texto, float opacidade, Vector2 mouse);
// Texto clicável (link). Retorna 1 se foi clicado.
int link_texto(const char *texto, float x_centro, float y, float tamanho, Vector2 mouse);

// ---------- Teclado ----------
// Igual a IsKeyPressed, mas repete enquanto a tecla está segurada
// (para o Backspace e as setas funcionarem como num campo de texto normal).
int tecla_com_repeticao(int tecla);

// ---------- Foguete e efeitos ----------
void desenhar_foguete(Vector2 centro, float angulo_graus, float tempo);
void criar_explosao(Vector2 pos, char letra);
void atualizar_e_desenhar_efeitos(float dt);
void limpar_efeitos(void);

#endif