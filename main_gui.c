// ============================================================
//  main_gui.c — versão com interface gráfica do ContraSenha
//
//  Telas:  INÍCIO  ->  JOGO  ->  VITÓRIA  ->  RANKING
//
//  A lógica é a MESMA da versão de terminal:
//   - jogo.c    (senha, cursor, confirmação, regras desbloqueando)
//   - regras.c  (lista encadeada das 12 regras)
//   - matriz.c  (mapa onde o foguete anda e quica)
//   - ranking.c (leitura/escrita do ranking.txt)
//  Este arquivo só cuida de desenhar e de ler teclado/mouse.
// ============================================================
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <math.h>

#include "raylib.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>   // versão para navegador
#endif
#include "interface.h"
#include "jogo.h"
#include "regras.h"
#include "matriz.h"
#include "ranking.h"

// ------------------------------------------------------------
//  Textos
// ------------------------------------------------------------
#define TEXTO_1 "Hoje em dia, as senhas são utilizadas para tudo no nosso cotidiano. " \
                "Quanto mais difíceis de serem adivinhadas, mais seguras estão nossas informações."
#define TEXTO_2 "**ContraSenha** é um jogo onde você tem que obedecer todas as nossas regras " \
                "para criar sua senha segura e manter seus dados a salvo. " \
                "Será que você consegue cumprir todos os requisitos?"

// ------------------------------------------------------------
//  Posições (em pixels da tela virtual de 1600x900,
//  medidas a partir das telas de referência do Canva)
// ------------------------------------------------------------
#define ALTURA_CABECALHO 120
// A caixa da senha agora é o próprio "mapa" do terminal: a senha fica
// centralizada na linha do meio e o foguete quica só aqui dentro.
static const Rectangle CAIXA_SENHA       = { 380, 195, 840, 375 };
static const Rectangle CAIXA_CONFIRMACAO = { 380, 655, 840, 86 };
static const Rectangle BOTAO_INICIAR     = { 621, 673, 361, 84 };
#define X_CARTAO       380
#define LARGURA_CARTAO 840
#define Y_CARTOES      609
#define TAM_TEXTO_CAIXA 24
#define MARGEM_CAIXA    34

// Área onde o foguete voa: o mapa 21x68 da matriz.c é "esticado" sobre a
// caixa cinza. A linha do meio do mapa (linha 10) é a linha da senha —
// é ali que o foguete acerta as letras, igual ao terminal.
// Quanto MAIS linhas, MENOS vezes o foguete passa pela senha (use número ímpar).
#define ARENA CAIXA_SENHA
#define LINHAS_MAPA  21
#define COLUNAS_MAPA 68
#define MS_POR_PASSO 500   // normal: o foguete anda uma casa a cada 0,5 s (igual ao terminal)
#define MS_POR_PASSO_DIFICIL 200   // dificil: o foguete anda mais rapido

typedef enum { TELA_INICIO, TELA_NIVEL, TELA_JOGO, TELA_VITORIA, TELA_RANKING } Tela;

// ------------------------------------------------------------
//  Estado da interface
// ------------------------------------------------------------
static Tela tela = TELA_INICIO;
static int nivel_escolhido = 2;   // 1 = facil, 2 = normal, 3 = dificil, 4 = extremo
static EstadoJogo *jogo = NULL;
static Texture2D logo;
static Camera2D camera;
static float borda_esq, borda_dir;   // bordas reais da janela, em coordenadas virtuais
static int    estreito = 0;          // 1 = tela estreita (celular em pé, iPad em pé): mostra só a coluna do meio
static int    tela_de_toque = 0;     // 1 = iPad/celular (sem mouse)

// tela de início
static float tempo_inicio_tela = 0;
static int   clicou_para_continuar = 0;
static float letras_escritas = 0;
static int   total_letras_texto2 = 1;
static float aparecer_botao = 0;

// tela de jogo
static time_t inicio_partida;
static float  acumulado_ms = 0;
static int    foguete_ant_x, foguete_ant_y;
static int    ja_colidiu = 0;
// segundo foguete (só no nível extremo)
static Monstrinho foguete2;
static int    foguete2_ant_x, foguete2_ant_y;
static int    ja_colidiu2 = 0;
static float  rolagem_senha = 0, rolagem_confirmacao = 0, rolagem_regras = 0;
static double revelar_ate = 0;
static double ultima_digitacao = 0;
static float  aparecer_regra[16];
static float  aparecer_confirmacao = 0;
static int    tempo_total = 0;

// vitória / ranking
static char nome_jogador[TAM_NOME];
static char ultimo_nome[TAM_NOME] = "";
static int  ultimo_tempo = -1;
static int  nivel_ranking = 2;   // qual aba do ranking está aberta

// ------------------------------------------------------------
//  Ajudantes
// ------------------------------------------------------------
static void recortar(Rectangle r) {
    // BeginScissorMode usa pixels reais da janela, então converte
    Vector2 a = GetWorldToScreen2D((Vector2){ r.x, r.y }, camera);
    Vector2 b = GetWorldToScreen2D((Vector2){ r.x + r.width, r.y + r.height }, camera);
    BeginScissorMode((int)a.x, (int)a.y, (int)(b.x - a.x), (int)(b.y - a.y));
}

static void desenhar_logo(float x, float y, float altura, float opacidade) {
    float largura = altura * logo.width / (float)logo.height;
    DrawTexturePro(logo, (Rectangle){ 0, 0, logo.width, logo.height },
                   (Rectangle){ x, y, largura, altura }, (Vector2){ 0, 0 }, 0, Fade(WHITE, opacidade));
}

static void desenhar_cabecalho(void) {
    DrawRectangleRec((Rectangle){ borda_esq, 0, borda_dir - borda_esq, ALTURA_CABECALHO }, COR_VERDE_CLARO);
    desenhar_logo(borda_esq + 18, 14, 90, 1);
    // "Criado por:" e os nomes um embaixo do outro
    const char *nomes[3] = {
        "Eraldo Carneiro Leão Neto",
        "Gabriella de Lima Albuquerque",
        "Laís Araújo Moura"
    };
    float x = borda_dir - 260;
    desenhar_texto(FONTE_NEGRITO, "Criado por:", x, 16, 16, COR_TEXTO);
    for (int i = 0; i < 3; i++) {
        desenhar_texto(FONTE_REGULAR, nomes[i], x, 40 + i * 22, 16, COR_TEXTO);
    }
}

// Largura dos 'n' primeiros caracteres de um texto
static float largura_prefixo(const char *texto, int n) {
    char tmp[256];
    if (n > 255) n = 255;
    memcpy(tmp, texto, n);
    tmp[n] = '\0';
    return largura_texto(FONTE_REGULAR, tmp, TAM_TEXTO_CAIXA);
}

// Onde começa (x) o texto dentro da caixa. Se 'centralizar' e o texto
// couber, fica no meio (como a senha no mapa do terminal); se não couber,
// encosta na esquerda e rola junto com o cursor.
static float inicio_do_texto(Rectangle caixa, float largura_total, float rolagem, int centralizar) {
    float visivel = caixa.width - 2 * MARGEM_CAIXA;
    if (centralizar && largura_total <= visivel) return caixa.x + caixa.width / 2 - largura_total / 2;
    return caixa.x + MARGEM_CAIXA - rolagem;
}

// Caixa cinza de digitar (estilo campo de login).
// 'mostrar' é o que aparece escrito; cursor_px_valido = 0 esconde o cursor.
static void desenhar_caixa_texto(Rectangle caixa, const char *mostrar, int cursor_px_valido,
                                 float cursor_px, float rolagem, const char *dica, int centralizar) {
    desenhar_sombra(caixa, 22, 10, 6, 35);
    desenhar_retangulo_arredondado(caixa, 22, COR_CINZA);

    Rectangle dentro = { caixa.x + MARGEM_CAIXA - 4, caixa.y, caixa.width - 2 * MARGEM_CAIXA + 8, caixa.height };
    float y_texto = y_centralizado(caixa.y + caixa.height / 2, TAM_TEXTO_CAIXA);
    float x_texto;

    recortar(dentro);
    if (mostrar[0] == '\0' && dica != NULL) {
        x_texto = inicio_do_texto(caixa, largura_texto(FONTE_REGULAR, dica, TAM_TEXTO_CAIXA), 0, centralizar);
        desenhar_texto(FONTE_REGULAR, dica, x_texto, y_texto, TAM_TEXTO_CAIXA, COR_PLACEHOLDER);
        x_texto = inicio_do_texto(caixa, 0, 0, centralizar);   // cursor no meio quando vazio
    } else {
        x_texto = inicio_do_texto(caixa, largura_texto(FONTE_REGULAR, mostrar, TAM_TEXTO_CAIXA), rolagem, centralizar);
        desenhar_texto(FONTE_REGULAR, mostrar, x_texto, y_texto, TAM_TEXTO_CAIXA, COR_TEXTO);
    }
    // cursor piscando (fica aceso logo depois de digitar)
    int aceso = fmod(GetTime(), 1.0) < 0.55 || GetTime() - ultima_digitacao < 0.6;
    if (cursor_px_valido && aceso) {
        float cx = x_texto + cursor_px;
        DrawRectangleRec((Rectangle){ cx, y_texto + 0.12f * TAM_TEXTO_CAIXA, 2.2f, 1.15f * TAM_TEXTO_CAIXA }, COR_TEXTO);
    }
    EndScissorMode();
}

// Ajusta a rolagem horizontal para o cursor sempre ficar visível
static float ajustar_rolagem(float rolagem, float cursor_px, float largura_total, float largura_visivel) {
    if (largura_total <= largura_visivel) return 0;
    if (cursor_px - rolagem > largura_visivel) rolagem = cursor_px - largura_visivel;
    if (cursor_px - rolagem < 0) rolagem = cursor_px;
    if (rolagem > largura_total - largura_visivel) rolagem = largura_total - largura_visivel;
    if (rolagem < 0) rolagem = 0;
    return rolagem;
}

// Centro (em pixels) de uma casa do mapa
static Vector2 centro_da_casa(int x, int y) {
    float lw = ARENA.width / COLUNAS_MAPA, lh = ARENA.height / LINHAS_MAPA;
    return (Vector2){ ARENA.x + (x + 0.5f) * lw, ARENA.y + (y + 0.5f) * lh };
}

// Qual letra da senha está desenhada na posição px? (-1 = nenhuma)
// Em que posição (entre as letras) foi o toque/clique na caixa: 0 = antes da 1ª letra
static int posicao_pelo_toque(Rectangle caixa, const char *texto, int tamanho, float rolagem,
                              int centralizar, float px) {
    float inicio = inicio_do_texto(caixa, largura_prefixo(texto, tamanho), rolagem, centralizar);
    int melhor = 0;
    float menor = 1e9f;
    for (int i = 0; i <= tamanho; i++) {
        float d = fabsf(inicio + largura_prefixo(texto, i) - px);
        if (d < menor) { menor = d; melhor = i; }
    }
    return melhor;
}

static int letra_na_posicao(float px) {
    float inicio = inicio_do_texto(CAIXA_SENHA, largura_prefixo(jogo->senha, jogo->tamanho_senha), rolagem_senha, 1);
    float vis_esq = CAIXA_SENHA.x + MARGEM_CAIXA - 4;
    float vis_dir = CAIXA_SENHA.x + CAIXA_SENHA.width - MARGEM_CAIXA + 4;
    if (px < vis_esq || px > vis_dir) return -1;
    for (int i = 0; i < jogo->tamanho_senha; i++) {
        float esq = inicio + largura_prefixo(jogo->senha, i);
        float dir = inicio + largura_prefixo(jogo->senha, i + 1);
        if (px >= esq && px < dir) return i;
    }
    return -1;
}

// ------------------------------------------------------------
//  Teclado da TELA (iPad / celular)
//  No navegador, a página manda para cá o que for digitado no
//  teclado virtual. Fica numa fila até o jogo ler.
// ------------------------------------------------------------
#ifdef __EMSCRIPTEN__
#define EXPORTAR EMSCRIPTEN_KEEPALIVE
#else
#define EXPORTAR
#endif

#define TAM_FILA 64
static int fila_texto[TAM_FILA];
static int inicio_fila = 0, fim_fila = 0;
static int apagar_pendentes = 0;

// chamada pela página: chegou uma letra do teclado da tela
EXPORTAR void receber_caractere(int c) {
    int proximo = (fim_fila + 1) % TAM_FILA;
    if (proximo == inicio_fila) return;   // fila cheia: ignora
    fila_texto[fim_fila] = c;
    fim_fila = proximo;
}

// chamada pela página: só abre o teclado da tela onde tem o que digitar
EXPORTAR int precisa_teclado(void) {
    return tela == TELA_JOGO || tela == TELA_VITORIA;
}

// chamada pela página: apertaram o "apagar" do teclado da tela
EXPORTAR void receber_apagar(void) {
    apagar_pendentes++;
}

// chamada pela página: apertaram o Enter do teclado da tela
// (no celular ele aperta e solta tão rápido que o IsKeyPressed não vê)
static int enter_pendente = 0;
EXPORTAR void receber_enter(void) {
    enter_pendente = 1;
}

static int apertou_enter(void) {
    if (enter_pendente) {
        enter_pendente = 0;
        return 1;
    }
    return IsKeyPressed(KEY_ENTER);
}

// Próxima letra digitada: primeiro a do teclado da tela, depois a do teclado normal
static int proximo_caractere(void) {
    if (inicio_fila != fim_fila) {
        int c = fila_texto[inicio_fila];
        inicio_fila = (inicio_fila + 1) % TAM_FILA;
        return c;
    }
    return GetCharPressed();
}

// Apertaram Backspace? (teclado normal ou da tela)
static int apertou_apagar(void) {
    if (apagar_pendentes > 0) {
        apagar_pendentes--;
        return 1;
    }
    return tecla_com_repeticao(KEY_BACKSPACE);
}

static void voltar_para_inicio(void) {
    tela = TELA_INICIO;
    tempo_inicio_tela = 0;
    clicou_para_continuar = 0;
    letras_escritas = 0;
    aparecer_botao = 0;
}

static void iniciar_partida(void) {
    if (jogo != NULL) finalizar_jogo(&jogo);
    jogo = inicializar_jogo(LINHAS_MAPA, COLUNAS_MAPA);
    if (jogo == NULL) {
        printf("Erro ao inicializar o jogo!\n");
        exit(1);
    }
    jogo->nivel = nivel_escolhido;
    inicio_partida = time(NULL);
    acumulado_ms = 0;
    foguete_ant_x = jogo->monstrinho.x;
    foguete_ant_y = jogo->monstrinho.y;
    ja_colidiu = 0;

    // o segundo foguete começa no canto oposto (direita), indo para a esquerda
    foguete2.x = COLUNAS_MAPA - 3;
    foguete2.y = 2;
    foguete2.dir_x = -1;
    foguete2.dir_y = 1;
    strcpy(foguete2.icone, "🚀");
    foguete2_ant_x = foguete2.x;
    foguete2_ant_y = foguete2.y;
    ja_colidiu2 = 0;
    rolagem_senha = rolagem_confirmacao = rolagem_regras = 0;
    revelar_ate = 0;
    aparecer_confirmacao = 0;
    for (int i = 0; i < 16; i++) aparecer_regra[i] = 0;
    limpar_efeitos();
    tela = TELA_JOGO;
}

// ============================================================
//  TELA 1 — INÍCIO
// ============================================================
static void tela_inicio(Vector2 mouse, float dt) {
    tempo_inicio_tela += dt;
    float fade = tempo_inicio_tela / 0.8f;
    if (fade > 1) fade = 1;

    desenhar_logo(800 - 356, 145, 191, fade);
    desenhar_texto_rico(TEXTO_1, 400, 378, 800, 25, ALINHAR_CENTRO, Fade(COR_TEXTO, fade), -1, NULL, FONTE_REGULAR);

    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER);

    if (!clicou_para_continuar) {
        // "Clique em qualquer lugar para continuar" pulsando
        float pulso = 0.45f + 0.55f * (0.5f + 0.5f * sinf(GetTime() * 3.2f));
        const char *dica = "Clique em qualquer lugar para continuar";
        float w = largura_texto(FONTE_MEDIA, dica, 21);
        desenhar_texto(FONTE_MEDIA, dica, 800 - w / 2, 545, 21, Fade(COR_VERDE_HOVER, pulso * fade));
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        if (clique && tempo_inicio_tela > 0.3f) clicou_para_continuar = 1;
        return;
    }

    // efeito máquina de escrever no segundo parágrafo
    int escrevendo = letras_escritas < total_letras_texto2;
    if (escrevendo) {
        letras_escritas += 48 * dt;   // velocidade: letras por segundo
        if (clique) letras_escritas = total_letras_texto2;   // clicar de novo completa o texto
    }
    desenhar_texto_rico(TEXTO_2, 400, 516, 800, 25, ALINHAR_CENTRO, COR_TEXTO,
                        (int)letras_escritas, &total_letras_texto2, FONTE_REGULAR);

    // quando termina de escrever, o botão aparece
    if (!escrevendo) {
        aparecer_botao += dt / 0.45f;
        if (aparecer_botao > 1) aparecer_botao = 1;
        Rectangle b = BOTAO_INICIAR;
        b.y += 12 * (1 - aparecer_botao);
        int iniciar = botao(b, "Iniciar", aparecer_botao, mouse);
        if (aparecer_botao >= 1 && IsKeyPressed(KEY_ENTER)) iniciar = 1;
        if (iniciar) {
            tela = TELA_NIVEL;   // antes de jogar, escolhe o nivel
            return;
        }
        if (aparecer_botao >= 1 && link_texto("Ver ranking", 800, 785, 19, mouse)) {
            ultimo_tempo = -1;
            nivel_ranking = nivel_escolhido;
            tela = TELA_RANKING;
        }
    }
}

// ============================================================
//  TELA DE NÍVEL — fácil, normal ou difícil
// ============================================================
static void tela_nivel(Vector2 mouse, float dt) {
    (void)dt;
    desenhar_cabecalho();

    const char *titulo = "Escolha o nível";
    float w = largura_texto(FONTE_NEGRITO, titulo, 40);
    desenhar_texto(FONTE_NEGRITO, titulo, 800 - w / 2, 230, 40, COR_TEXTO);

    // quatro botões lado a lado (na tela estreita, em 2 linhas de 2)
    const char *nomes[4] = { "Fácil", "Normal", "Difícil", "Extremo" };
    int escolheu = 0;
    for (int i = 0; i < 4; i++) {
        Rectangle b = { 235 + i * 290, 380, 260, 84 };
        if (estreito) {
            b = (Rectangle){ 420 + (i % 2) * 400, 330 + (i / 2) * 110, 360, 84 };
        }
        if (botao(b, nomes[i], 1, mouse)) escolheu = i + 1;
    }

    // também dá para escolher pelo teclado: 1, 2, 3 ou 4
    if (IsKeyPressed(KEY_ONE)) escolheu = 1;
    if (IsKeyPressed(KEY_TWO)) escolheu = 2;
    if (IsKeyPressed(KEY_THREE)) escolheu = 3;
    if (IsKeyPressed(KEY_FOUR)) escolheu = 4;

    if (escolheu != 0) {
        nivel_escolhido = escolheu;
        iniciar_partida();
        return;
    }
    if (link_texto("Voltar ao início", 800, estreito ? 580 : 540, 19, mouse)) voltar_para_inicio();
}

// Quanto tempo o foguete leva para andar uma casa, de acordo com o nível
static float ms_por_passo(void) {
    if (jogo->nivel >= 3) return MS_POR_PASSO_DIFICIL;   // difícil e extremo
    return MS_POR_PASSO;
}

// ============================================================
//  TELA 2 — JOGO
// ============================================================
static void ler_teclado_jogo(void) {
    int confirmando = jogo->fase_confirmacao;
    int c;
    while ((c = proximo_caractere()) > 0) {
        if (c >= 32 && c <= 126) {   // mesmos caracteres aceitos no terminal
            if (confirmando) inserir_caractere_confirmacao(jogo, (char)c);
            else inserir_caractere_na_posicao(jogo, (char)c);
            ultima_digitacao = GetTime();
        }
    }
    if (apertou_apagar()) {
        if (confirmando) apagar_caractere_confirmacao(jogo);
        else apagar_caractere_na_posicao(jogo);
        ultima_digitacao = GetTime();
    }
    int *cursor = confirmando ? &jogo->posicao_cursor_confirmacao : &jogo->posicao_cursor;
    int tamanho = confirmando ? jogo->tamanho_confirmacao : jogo->tamanho_senha;
    if (tecla_com_repeticao(KEY_LEFT) && *cursor > 0) { (*cursor)--; ultima_digitacao = GetTime(); }
    if (tecla_com_repeticao(KEY_RIGHT) && *cursor < tamanho) { (*cursor)++; ultima_digitacao = GetTime(); }
    if (IsKeyPressed(KEY_HOME)) *cursor = 0;
    if (IsKeyPressed(KEY_END)) *cursor = tamanho;

    // na confirmação: "ver" + Enter mostra a senha por 3 segundos (igual ao terminal)
    // Aceita "ver", "Ver", "VER", "ver " e também "...ver" no fim do que já foi digitado.
    if (apertou_enter() && confirmando) {
        int n = jogo->tamanho_confirmacao;
        while (n > 0 && jogo->senha_confirmacao[n - 1] == ' ') n--;   // ignora espaços no fim
        if (n >= 3 && tolower((unsigned char)jogo->senha_confirmacao[n - 3]) == 'v'
                   && tolower((unsigned char)jogo->senha_confirmacao[n - 2]) == 'e'
                   && tolower((unsigned char)jogo->senha_confirmacao[n - 1]) == 'r') {
            revelar_ate = GetTime() + 3.0;
            // tira o "ver" da caixa e deixa o resto que já estava digitado
            jogo->tamanho_confirmacao = n - 3;
            jogo->senha_confirmacao[n - 3] = '\0';
            jogo->posicao_cursor_confirmacao = n - 3;
        }
    }
}

// Um passo de UM foguete: vê se bateu numa letra e anda uma casa.
// Recebe ponteiros porque serve tanto para o foguete 1 quanto para o 2.
static void passo_do_foguete(Monstrinho *m, int *ja_bateu, int *ant_x, int *ant_y) {
    int linha_senha = jogo->mapa->linhas / 2;

    // o foguete acabou de chegar na casa atual: bateu numa letra?
    if (m->y == linha_senha) {
        if (!*ja_bateu && jogo->tamanho_senha > 0) {
            Vector2 pos = centro_da_casa(m->x, m->y);
            int atingido = letra_na_posicao(pos.x);
            if (atingido >= 0) {
                criar_explosao(pos, jogo->senha[atingido]);
                destruir_caractere_senha(jogo, atingido);
                // o cursor vai para o buraco: é só digitar de novo a letra que sumiu
                if (!jogo->fase_confirmacao) jogo->posicao_cursor = atingido;
                *ja_bateu = 1;
            }
        }
    } else {
        *ja_bateu = 0;
    }

    // anda uma casa no mapa (mesma função do terminal, com o quique nas bordas)
    *ant_x = m->x;
    *ant_y = m->y;
    mover_monstrinho(m, jogo->mapa);
}

static void mover_foguete(float dt) {
    acumulado_ms += dt * 1000;
    while (acumulado_ms >= ms_por_passo()) {
        acumulado_ms -= ms_por_passo();

        passo_do_foguete(&jogo->monstrinho, &ja_colidiu, &foguete_ant_x, &foguete_ant_y);
        if (jogo->nivel == 4) {   // extremo: segundo foguete
            passo_do_foguete(&foguete2, &ja_colidiu2, &foguete2_ant_x, &foguete2_ant_y);
        }
        desenha_senha(jogo->mapa, jogo->senha, &jogo->monstrinho);   // mantém a matriz atualizada
    }
}

// Desenha um foguete deslizando da casa anterior até a casa atual
static void desenhar_um_foguete(Monstrinho *m, int ant_x, int ant_y) {
    Vector2 de = centro_da_casa(ant_x, ant_y);
    Vector2 para = centro_da_casa(m->x, m->y);
    float t = acumulado_ms / ms_por_passo();
    Vector2 pos = { de.x + (para.x - de.x) * t, de.y + (para.y - de.y) * t };
    float ang = atan2f(para.y - de.y, para.x - de.x) * RAD2DEG;
    desenhar_foguete(pos, ang, GetTime());
}

// Cartão de regra COMPACTO: "Regra N" numa faixa à esquerda e a descrição
// do lado. Assim cabem várias regras na tela ao mesmo tempo.
#define LARGURA_ETIQUETA 140                                   // faixa verde com "Regra N"
#define LARGURA_DESCRICAO (LARGURA_CARTAO - LARGURA_ETIQUETA - 50)
#define TAM_DESCRICAO 21
#define ESPACO_ENTRE_CARTOES 12

static float altura_descricao(const char *descricao) {
    int dummy;
    return desenhar_texto_rico(descricao, -5000, -5000, LARGURA_DESCRICAO, TAM_DESCRICAO,
                               ALINHAR_ESQUERDA, BLANK, 0, &dummy, FONTE_REGULAR);
}

static float altura_cartao(const char *descricao) {
    float h = altura_descricao(descricao) + 30;
    if (h < 64) h = 64;
    return h;
}

static void desenhar_cartao_regra(Regra *r, float y, float aparecer) {
    float h_desc = altura_descricao(r->descricao);
    float h = altura_cartao(r->descricao);
    y += 14 * (1 - aparecer);

    Rectangle cartao = { X_CARTAO, y, LARGURA_CARTAO, h };
    desenhar_sombra(cartao, 12, 20, 8, (int)(45 * aparecer));
    desenhar_retangulo_arredondado(cartao, 12, Fade(COR_VERDE_CLARO, aparecer));

    // faixa da esquerda (o retângulo extra deixa o lado direito dela reto)
    desenhar_retangulo_arredondado((Rectangle){ X_CARTAO, y, LARGURA_ETIQUETA, h }, 12, Fade(COR_VERDE_MEDIO, aparecer));
    DrawRectangleRec((Rectangle){ X_CARTAO + LARGURA_ETIQUETA - 12, y, 12, h }, Fade(COR_VERDE_MEDIO, aparecer));

    char titulo[32];
    snprintf(titulo, sizeof(titulo), "Regra %d", r->id);
    float wt = largura_texto(FONTE_NEGRITO, titulo, 22);
    desenhar_texto(FONTE_NEGRITO, titulo, X_CARTAO + (LARGURA_ETIQUETA - wt) / 2, y_centralizado(y + h / 2, 22), 22,
                   Fade(COR_TEXTO, aparecer));
    desenhar_texto_rico(r->descricao, X_CARTAO + LARGURA_ETIQUETA + 25, y + (h - h_desc) / 2, LARGURA_DESCRICAO,
                        TAM_DESCRICAO, ALINHAR_ESQUERDA, Fade(COR_TEXTO, aparecer), -1, NULL, FONTE_REGULAR);
}

static void tela_jogo(Vector2 mouse, float dt) {
    (void)mouse;
    if (IsKeyPressed(KEY_TAB)) {   // TAB sai da partida (volta para o início)
        voltar_para_inicio();
        return;
    }

    ler_teclado_jogo();
    atualizar_regras(jogo);   // valida as regras e desbloqueia as próximas (jogo.c)
    int confirmando = jogo->fase_confirmacao;

    // venceu? (confirmação igual à senha)
    if (confirmando && jogo->tamanho_confirmacao > 0 && strcmp(jogo->senha, jogo->senha_confirmacao) == 0) {
        tempo_total = (int)(time(NULL) - inicio_partida);
        nome_jogador[0] = '\0';
        tela = TELA_VITORIA;
        return;
    }

    // no fácil (nível 1) não tem foguete
    if (!confirmando && jogo->nivel != 1) mover_foguete(dt);

    desenhar_cabecalho();

    // ---- caixa da senha ----
    desenhar_texto(FONTE_NEGRITO, "Digite sua senha:", CAIXA_SENHA.x, 146, 22, COR_TEXTO);
    // botão de voltar (no celular não tem a tecla TAB)
    if (link_texto("Voltar ao início", CAIXA_SENHA.x + CAIXA_SENHA.width - 80, 146, 18, mouse)) {
        voltar_para_inicio();
        return;
    }
    float largura_visivel = CAIXA_SENHA.width - 2 * MARGEM_CAIXA;

    // no celular/iPad: setas na tela para andar pela senha (o dedo é grosso para acertar entre letras)
    Rectangle base_setas = confirmando ? CAIXA_CONFIRMACAO : CAIXA_SENHA;
    float y_setas = confirmando ? base_setas.y + 16 : base_setas.y + base_setas.height - 66;   // dentro da caixa, no canto
    Rectangle seta_esq = { base_setas.x + base_setas.width - 156, y_setas, 66, 54 };
    Rectangle seta_dir = { base_setas.x + base_setas.width - 80,  y_setas, 66, 54 };
    int nas_setas = tela_de_toque && (CheckCollisionPointRec(mouse, seta_esq) || CheckCollisionPointRec(mouse, seta_dir));

    // tocar/clicar na senha coloca o cursor ali (para consertar o que o foguete destruiu)
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !nas_setas) {
        if (!confirmando && CheckCollisionPointRec(mouse, CAIXA_SENHA)) {
            jogo->posicao_cursor = posicao_pelo_toque(CAIXA_SENHA, jogo->senha, jogo->tamanho_senha,
                                                      rolagem_senha, 1, mouse.x);
            ultima_digitacao = GetTime();
        } else if (confirmando && CheckCollisionPointRec(mouse, CAIXA_CONFIRMACAO)) {
            jogo->posicao_cursor_confirmacao = posicao_pelo_toque(CAIXA_CONFIRMACAO, jogo->senha_confirmacao,
                                                                  jogo->tamanho_confirmacao, rolagem_confirmacao, 0, mouse.x);
            ultima_digitacao = GetTime();
        }
    }
    if (!confirmando) {
        float cursor_px = largura_prefixo(jogo->senha, jogo->posicao_cursor);
        float total = largura_prefixo(jogo->senha, jogo->tamanho_senha);
        rolagem_senha = ajustar_rolagem(rolagem_senha, cursor_px, total, largura_visivel);
        desenhar_caixa_texto(CAIXA_SENHA, jogo->senha, 1, cursor_px, rolagem_senha,
                             tela_de_toque ? "Toque aqui para digitar..." : "Comece a digitar...", 1);
    } else {
        // senha escondida com bolinhas (ou revelada por 3 s com "ver")
        char mostrar[800];
        if (GetTime() < revelar_ate) {
            snprintf(mostrar, sizeof(mostrar), "%s", jogo->senha);
        } else {
            int n = 0;
            for (int i = 0; i < jogo->tamanho_senha && n < (int)sizeof(mostrar) - 4; i++) {
                memcpy(mostrar + n, "\xE2\x80\xA2", 3);   // •
                n += 3;
            }
            mostrar[n] = '\0';
        }
        float total = largura_texto(FONTE_REGULAR, mostrar, TAM_TEXTO_CAIXA);
        float rol = total > largura_visivel ? total - largura_visivel : 0;
        desenhar_caixa_texto(CAIXA_SENHA, mostrar, 0, 0, rol, NULL, 1);
    }

    // ---- regras (cartões) ----
    if (!confirmando) {
        // altura total, para permitir rolar com a rodinha do mouse se não couber
        float total_h = 0;
        for (Regra *r = jogo->lista_regras; r != NULL; r = r->next)
            if (r->ativa && !r->cumprida) total_h += altura_cartao(r->descricao) + ESPACO_ENTRE_CARTOES;
        float disponivel = ALTURA_VIRTUAL - Y_CARTOES - 50;
        rolagem_regras -= GetMouseWheelMove() * 60;
        if (rolagem_regras > total_h - disponivel) rolagem_regras = total_h - disponivel;
        if (rolagem_regras < 0) rolagem_regras = 0;

        recortar((Rectangle){ borda_esq, CAIXA_SENHA.y + CAIXA_SENHA.height + 8, borda_dir - borda_esq,
                              ALTURA_VIRTUAL - (CAIXA_SENHA.y + CAIXA_SENHA.height + 8) - 44 });
        float y = Y_CARTOES - rolagem_regras;
        for (Regra *r = jogo->lista_regras; r != NULL; r = r->next) {
            int id = r->id < 16 ? r->id : 15;
            if (r->ativa && !r->cumprida) {
                aparecer_regra[id] += dt / 0.35f;   // animação de entrada
                if (aparecer_regra[id] > 1) aparecer_regra[id] = 1;
                desenhar_cartao_regra(r, y, aparecer_regra[id]);
                y += altura_cartao(r->descricao) + ESPACO_ENTRE_CARTOES;
            } else {
                aparecer_regra[id] = 0;
            }
        }
        EndScissorMode();
    } else {
        // ---- fase de confirmação ----
        aparecer_confirmacao += dt / 0.4f;
        if (aparecer_confirmacao > 1) aparecer_confirmacao = 1;
        float a = aparecer_confirmacao;

        desenhar_texto(FONTE_NEGRITO, "Confirme sua senha:", CAIXA_CONFIRMACAO.x, 606, 22, Fade(COR_TEXTO, a));
        float cursor_px = largura_prefixo(jogo->senha_confirmacao, jogo->posicao_cursor_confirmacao);
        float total = largura_prefixo(jogo->senha_confirmacao, jogo->tamanho_confirmacao);
        rolagem_confirmacao = ajustar_rolagem(rolagem_confirmacao, cursor_px, total, largura_visivel);
        desenhar_caixa_texto(CAIXA_CONFIRMACAO, jogo->senha_confirmacao, 1, cursor_px, rolagem_confirmacao,
                             "Digite a mesma senha...", 0);

        const char *aviso = "Todas as regras foram cumpridas! Digite a mesma senha para confirmar. "
                            "Esqueceu? Clique em **Ver senha** (a confirmação recomeça do zero).";
        if (tela_de_toque) aviso = "Todas as regras foram cumpridas! Digite a mesma senha para confirmar. "
                                   "Esqueceu? Toque em **Ver senha** (a confirmação recomeça do zero).";
        desenhar_texto_rico(aviso, CAIXA_CONFIRMACAO.x, CAIXA_CONFIRMACAO.y + CAIXA_CONFIRMACAO.height + 26,
                            CAIXA_CONFIRMACAO.width, 20, ALINHAR_CENTRO, Fade(COR_TEXTO, a), -1, NULL, FONTE_REGULAR);
    }

    // ---- foguete (só aparece dentro da caixa, como no mapa do terminal) ----
    if (!confirmando && jogo->nivel != 1) {
        recortar(CAIXA_SENHA);
        desenhar_um_foguete(&jogo->monstrinho, foguete_ant_x, foguete_ant_y);
        if (jogo->nivel == 4) {   // extremo: segundo foguete
            desenhar_um_foguete(&foguete2, foguete2_ant_x, foguete2_ant_y);
        }
        EndScissorMode();
    }
    atualizar_e_desenhar_efeitos(dt);

    // ---- rodapé com os controles ----
    // botão para ver a senha por 3 segundos (computador, celular e iPad)
    if (confirmando) {
        Rectangle ver = { CAIXA_SENHA.x + CAIXA_SENHA.width - 236, CAIXA_SENHA.y + CAIXA_SENHA.height - 66, 222, 54 };
        if (botao(ver, "Ver senha", 1, mouse)) {
            revelar_ate = GetTime() + 3.0;
            // quem olhou a senha recomeça a confirmação do zero
            jogo->tamanho_confirmacao = 0;
            jogo->posicao_cursor_confirmacao = 0;
            jogo->senha_confirmacao[0] = '\0';
            rolagem_confirmacao = 0;
        }
    }

    if (tela_de_toque) {
        int *cur = confirmando ? &jogo->posicao_cursor_confirmacao : &jogo->posicao_cursor;
        int tam  = confirmando ? jogo->tamanho_confirmacao : jogo->tamanho_senha;
        if (botao(seta_esq, "<", 1, mouse) && *cur > 0)   { (*cur)--; ultima_digitacao = GetTime(); }
        if (botao(seta_dir, ">", 1, mouse) && *cur < tam) { (*cur)++; ultima_digitacao = GetTime(); }
    }

    const char *ajuda = "Clique ou use as setas para andar pela senha  ·  Backspace apaga  ·  TAB volta ao início";
    if (tela_de_toque) ajuda = "Toque na senha para abrir o teclado e escolher onde digitar  ·  < > andam pela senha";
    float w = largura_texto(FONTE_MEDIA, ajuda, 16);
    desenhar_texto(FONTE_MEDIA, ajuda, 800 - w / 2, ALTURA_VIRTUAL - 36, 16, COR_PLACEHOLDER);
}

// ============================================================
//  TELA 3 — VITÓRIA (salvar no ranking)
// ============================================================
static void salvar_e_ir_para_ranking(void) {
    for (int i = 0; nome_jogador[i]; i++)
        if (nome_jogador[i] == ';') nome_jogador[i] = ' ';   // ';' quebraria o arquivo
    registrar_no_ranking(jogo->nivel, nome_jogador, tempo_total);   // salva no ranking do nível jogado
#ifdef __EMSCRIPTEN__
    // no navegador, grava a pasta /salvos de verdade (senão some ao fechar a aba)
    EM_ASM( FS.syncfs(false, function (erro) {}); );
    // e manda para o ranking online (todo mundo vê, inclusive o placar da mesa)
    EM_ASM({
        if (window.salvarNoRankingOnline) salvarNoRankingOnline(UTF8ToString($0), $1, $2);
    }, nome_jogador, tempo_total, jogo->nivel);
#endif
    snprintf(ultimo_nome, sizeof(ultimo_nome), "%s", nome_jogador);
    ultimo_tempo = tempo_total;
    nivel_ranking = jogo->nivel;
    tela = TELA_RANKING;
}

static void tela_vitoria(Vector2 mouse, float dt) {
    (void)dt;
    desenhar_cabecalho();

    const char *titulo = "Senha alterada com sucesso!";
    float w = largura_texto(FONTE_NEGRITO, titulo, 40);
    desenhar_texto(FONTE_NEGRITO, titulo, 800 - w / 2, 190, 40, COR_TEXTO);
    desenhar_texto_rico("Agora seus dados estão seguros.", 400, 250, 800, 25, ALINHAR_CENTRO, COR_TEXTO, -1, NULL, FONTE_REGULAR);

    char tempo[64];
    snprintf(tempo, sizeof(tempo), "Seu tempo: **%d segundos**", tempo_total);
    Rectangle selo = { 800 - 170, 308, 340, 56 };
    desenhar_retangulo_arredondado(selo, 28, COR_VERDE_CLARO);
    desenhar_texto_rico(tempo, selo.x, y_centralizado(selo.y + 28, 23), selo.width, 23, ALINHAR_CENTRO, COR_TEXTO, -1, NULL, FONTE_REGULAR);

    // digitação do nome (aceita acentos)
    int c;
    while ((c = proximo_caractere()) > 0) {
        if (c >= 32 && c != ';') {
            int bytes;
            const char *utf8 = CodepointToUTF8(c, &bytes);
            int len = strlen(nome_jogador);
            if (len + bytes < 30) {
                memcpy(nome_jogador + len, utf8, bytes);
                nome_jogador[len + bytes] = '\0';
                ultima_digitacao = GetTime();
            }
        }
    }
    if (apertou_apagar()) {
        int len = strlen(nome_jogador);
        while (len > 0 && ((unsigned char)nome_jogador[len - 1] & 0xC0) == 0x80) len--;   // apaga a letra inteira
        if (len > 0) len--;
        nome_jogador[len] = '\0';
    }

    desenhar_texto(FONTE_NEGRITO, "Digite seu nome para entrar no ranking:", 478, 420, 22, COR_TEXTO);
    float cursor_px = largura_texto(FONTE_REGULAR, nome_jogador, TAM_TEXTO_CAIXA);
    Rectangle caixa = { 489, 470, 632, 86 };
    desenhar_caixa_texto(caixa, nome_jogador, 1, cursor_px, 0, "Seu nome...", 0);

    int pode_salvar = nome_jogador[0] != '\0';
    Rectangle b = { 621, 610, 361, 84 };
    if (botao(b, "Salvar no ranking", pode_salvar ? 1.0f : 0.5f, mouse) && pode_salvar) {
        salvar_e_ir_para_ranking();
        return;
    }
    if (pode_salvar && IsKeyPressed(KEY_ENTER)) {
        salvar_e_ir_para_ranking();
        return;
    }
    if (link_texto("Pular", 800, 722, 19, mouse)) {
        ultimo_tempo = -1;
        nivel_ranking = jogo->nivel;
        tela = TELA_RANKING;
    }
}

// ============================================================
//  TELA 4 — RANKING (lê o ranking.txt com ranking.c)
// ============================================================
static void tela_ranking(Vector2 mouse, float dt) {
    (void)dt;
    desenhar_cabecalho();

    const char *titulo = "Ranking";
    float w = largura_texto(FONTE_NEGRITO, titulo, 40);
    desenhar_texto(FONTE_NEGRITO, titulo, 800 - w / 2, 145, 40, COR_TEXTO);

    // abas: um ranking para cada nível
    const char *nomes[4] = { "Fácil", "Normal", "Difícil", "Extremo" };
    for (int i = 0; i < 4; i++) {
        Rectangle aba = { 482 + i * 162, 200, 150, 44 };
        int selecionada = (nivel_ranking == i + 1);
        int em_cima = CheckCollisionPointRec(mouse, aba);
        Color fundo = selecionada ? COR_VERDE_MEDIO : (em_cima ? COR_VERDE_HOVER : COR_VERDE_CLARO);
        desenhar_retangulo_arredondado(aba, 22, fundo);
        Color cor = (selecionada || em_cima) ? WHITE : COR_TEXTO;
        float wn = largura_texto(FONTE_SEMIBOLD, nomes[i], 20);
        desenhar_texto(FONTE_SEMIBOLD, nomes[i], aba.x + (aba.width - wn) / 2, y_centralizado(aba.y + 22, 20), 20, cor);
        if (em_cima) {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) nivel_ranking = i + 1;
        }
    }

    Jogador *lista = carregar_ranking(nivel_ranking);
    int n = 0;
    for (Jogador *j = lista; j != NULL && n < MAX_RANKING; j = j->next) n++;

    float y0 = 268, h_topo = 60, h_linha = 40;
    float h_corpo = (n > 0 ? n * h_linha : h_linha) + 16;
    Rectangle cartao = { X_CARTAO, y0, LARGURA_CARTAO, h_topo + h_corpo };
    desenhar_sombra(cartao, 12, 28, 12, 55);
    desenhar_retangulo_arredondado(cartao, 12, COR_VERDE_CLARO);
    desenhar_retangulo_arredondado((Rectangle){ X_CARTAO, y0, LARGURA_CARTAO, h_topo }, 12, COR_VERDE_MEDIO);
    desenhar_texto(FONTE_NEGRITO, "#", X_CARTAO + 30, y_centralizado(y0 + 30, 21), 21, COR_TEXTO);
    desenhar_texto(FONTE_NEGRITO, "Nome", X_CARTAO + 90, y_centralizado(y0 + 30, 21), 21, COR_TEXTO);
    float wt = largura_texto(FONTE_NEGRITO, "Tempo", 21);
    desenhar_texto(FONTE_NEGRITO, "Tempo", X_CARTAO + LARGURA_CARTAO - 30 - wt, y_centralizado(y0 + 30, 21), 21, COR_TEXTO);

    if (n == 0) {
        desenhar_texto(FONTE_REGULAR, "Nenhum jogador no ranking ainda.", X_CARTAO + 30, y0 + h_topo + 12, 20, COR_TEXTO);
    }
    int pos = 1, destacou = 0;
    for (Jogador *j = lista; j != NULL && pos <= MAX_RANKING; j = j->next, pos++) {
        float y = y0 + h_topo + 8 + (pos - 1) * h_linha;
        int destaque = !destacou && ultimo_tempo >= 0 && nivel_ranking == nivel_escolhido && j->tempo == ultimo_tempo && strcmp(j->nome, ultimo_nome) == 0;
        if (destaque) {
            destacou = 1;
            desenhar_retangulo_arredondado((Rectangle){ X_CARTAO + 12, y, LARGURA_CARTAO - 24, h_linha - 4 }, 10,
                                           Fade(COR_VERDE_MEDIO, 0.55f));
        }
        TipoFonte f = destaque ? FONTE_NEGRITO : FONTE_REGULAR;
        char txt[64];
        snprintf(txt, sizeof(txt), "%d.", pos);
        desenhar_texto(FONTE_SEMIBOLD, txt, X_CARTAO + 30, y_centralizado(y + 20, 20), 20, COR_TEXTO);
        desenhar_texto(f, j->nome, X_CARTAO + 90, y_centralizado(y + 20, 20), 20, COR_TEXTO);
        snprintf(txt, sizeof(txt), "%d s", j->tempo);
        float wtx = largura_texto(f, txt, 20);
        desenhar_texto(f, txt, X_CARTAO + LARGURA_CARTAO - 30 - wtx, y_centralizado(y + 20, 20), 20, COR_TEXTO);
    }
    liberar_ranking(&lista);

    float y_botao = cartao.y + cartao.height + 36;
    if (y_botao > 760) y_botao = 760;
    if (botao((Rectangle){ 621, y_botao, 361, 76 }, "Jogar novamente", 1, mouse) || IsKeyPressed(KEY_ENTER)) {
        iniciar_partida();
        return;
    }
    if (link_texto("Voltar ao início", 800, y_botao + 92, 19, mouse)) voltar_para_inicio();
}

// ============================================================
//  UM QUADRO DO JOGO (chamado ~60 vezes por segundo)
// ============================================================
static int quer_sair = 0;

#ifdef __EMSCRIPTEN__
// No navegador, desenha na resolução REAL da tela. Celular, iPad e Mac têm
// 2 ou 3 pixels por ponto (Retina); sem isso a imagem fica borrada.
static void ajustar_tamanho_navegador(void) {
    double densidade = emscripten_get_device_pixel_ratio();
    if (densidade > 2) densidade = 2;   // acima de 2 não melhora e pesa mais
    // visualViewport = a parte da tela que aparece (sem o teclado da tela por cima)
    int largura = (int)(EM_ASM_INT({ var v = window.visualViewport; return Math.round(v ? v.width : window.innerWidth); }) * densidade);
    int altura  = (int)(EM_ASM_INT({ var v = window.visualViewport; return Math.round(v ? v.height : window.innerHeight); }) * densidade);
    if (largura != GetScreenWidth() || altura != GetScreenHeight()) {
        SetWindowSize(largura, altura);
    }
}
#endif

static void desenhar_quadro(void) {
    if (tela != TELA_JOGO) enter_pendente = 0;   // Enter de outra tela não vale na confirmação
#ifdef __EMSCRIPTEN__
    ajustar_tamanho_navegador();

    // saiu das telas de digitar? fecha o teclado da tela
    static Tela tela_antes = TELA_INICIO;
    if (tela != tela_antes) {
        if (!precisa_teclado()) EM_ASM({ document.getElementById('teclado').blur(); });
        tela_antes = tela;
    }
#endif
    float dt = GetFrameTime();
    if (dt > 0.1f) dt = 0.1f;

    // Ctrl+Q (ou Cmd+Q) fecha o jogo
    int ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
               IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);
    if (ctrl && IsKeyPressed(KEY_Q)) quer_sair = 1;

#ifndef __EMSCRIPTEN__
    // F11 = tela cheia (no navegador o próprio site cuida disso)
    if (IsKeyPressed(KEY_F11)) {
        if (!IsWindowFullscreen()) {
            int monitor = GetCurrentMonitor();
            SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
            ToggleFullscreen();
        } else {
            ToggleFullscreen();
            SetWindowSize(1280, 720);
        }
    }
#endif

    // escala a tela virtual 1600x900 para o tamanho real da janela.
    // Tela estreita (celular/iPad em pé): mostra só a coluna do meio (900 de largura),
    // onde ficam a caixa da senha, as regras e os botões, para tudo ficar maior.
    float sw = GetScreenWidth(), sh = GetScreenHeight();
    estreito = (sw / sh) < 1.3f;
    float largura_mostrada = estreito ? 900 : LARGURA_VIRTUAL;
    float escala = fminf(sw / largura_mostrada, sh / ALTURA_VIRTUAL);
    camera.zoom = escala;
    camera.target = (Vector2){ 0, 0 };
    camera.rotation = 0;
    float topo = (sh - ALTURA_VIRTUAL * escala) / 2;   // centraliza na vertical...
    if (estreito) topo = 0;                            // ...menos em pé: fica no alto (o teclado abre embaixo)
    camera.offset = (Vector2){ sw / 2 - (LARGURA_VIRTUAL / 2) * escala, topo };
    borda_esq = -camera.offset.x / escala;
    borda_dir = (sw - camera.offset.x) / escala;
    Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), camera);

    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    BeginDrawing();
    ClearBackground(COR_FUNDO);
    BeginMode2D(camera);

    switch (tela) {
        case TELA_INICIO:  tela_inicio(mouse, dt);  break;
        case TELA_NIVEL:   tela_nivel(mouse, dt);   break;
        case TELA_JOGO:    tela_jogo(mouse, dt);    break;
        case TELA_VITORIA: tela_vitoria(mouse, dt); break;
        case TELA_RANKING: tela_ranking(mouse, dt); break;
    }

    EndMode2D();
    EndDrawing();
}

// ============================================================
//  MAIN
// ============================================================
int main(void) {
    unsigned int flags = FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT;
#ifndef __EMSCRIPTEN__
    flags |= FLAG_WINDOW_RESIZABLE;   // no navegador quem ajusta o tamanho é ajustar_tamanho_navegador()
#endif
#ifdef __APPLE__
    flags |= FLAG_WINDOW_HIGHDPI;   // tela Retina do Mac fica nítida
#endif
    SetConfigFlags(flags);
    InitWindow(1280, 720, "ContraSenha");
#ifndef __EMSCRIPTEN__
    SetWindowMinSize(800, 450);   // no navegador não: no celular a tela é menor que isso
#endif
    SetExitKey(KEY_NULL);   // ESC não fecha o jogo (bom para a Mostra!)
    SetTargetFPS(60);

#ifdef __EMSCRIPTEN__
    tela_de_toque = EM_ASM_INT({ return ('ontouchstart' in window) ? 1 : 0; });
#endif

#ifndef __EMSCRIPTEN__
    // garante que os arquivos (assets/, ranking.txt) sejam achados
    ChangeDirectory(GetApplicationDirectory());
#endif

    carregar_fontes();
    logo = LoadTexture("assets/logo.png");
    GenTextureMipmaps(&logo);
    SetTextureFilter(logo, TEXTURE_FILTER_TRILINEAR);

#ifdef __EMSCRIPTEN__
    // No navegador quem repete o loop é o próprio navegador (uma vez por quadro).
    // Antes, monta a pasta /salvos guardada no navegador e carrega o ranking.
    EM_ASM(
        FS.mkdir('/salvos');
        FS.mount(IDBFS, {}, '/salvos');
        FS.syncfs(true, function (erro) {});
    );
    emscripten_set_main_loop(desenhar_quadro, 0, 1);
#else
    while (!WindowShouldClose() && !quer_sair) {
        desenhar_quadro();
    }
#endif

    if (jogo != NULL) finalizar_jogo(&jogo);
    UnloadTexture(logo);
    descarregar_fontes();
    CloseWindow();
    return 0;
}
