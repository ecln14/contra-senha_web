// ============================================================
//  interface.c — componentes visuais do ContraSenha (Raylib)
// ============================================================
#include "interface.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

// ------------------------------------------------------------
//  FONTES
// ------------------------------------------------------------
static Font fontes[TOTAL_FONTES];

void carregar_fontes(void) {
    // Letras que a fonte precisa ter: ASCII + acentos (ã, é, ç...) + • — …
    int codigos[260];
    int n = 0;
    for (int c = 32; c <= 255; c++) codigos[n++] = c;
    codigos[n++] = 0x2022;  // •  (senha escondida)
    codigos[n++] = 0x2014;  // —
    codigos[n++] = 0x2026;  // …

    const char *arquivos[TOTAL_FONTES] = {
        "assets/fontes/Poppins-Regular.ttf",
        "assets/fontes/Poppins-Medium.ttf",
        "assets/fontes/Poppins-SemiBold.ttf",
        "assets/fontes/Poppins-Bold.ttf",
    };

    for (int i = 0; i < TOTAL_FONTES; i++) {
        // carrega grande (64px) e usa mipmaps para ficar nítida em qualquer tamanho
        fontes[i] = LoadFontEx(arquivos[i], 64, codigos, n);
        GenTextureMipmaps(&fontes[i].texture);
        SetTextureFilter(fontes[i].texture, TEXTURE_FILTER_TRILINEAR);
    }
}

void descarregar_fontes(void) {
    for (int i = 0; i < TOTAL_FONTES; i++) UnloadFont(fontes[i]);
}

Font fonte(TipoFonte tipo) {
    return fontes[tipo];
}

// ------------------------------------------------------------
//  TEXTO
// ------------------------------------------------------------
// A Raylib mede a fonte pela altura da LINHA inteira; o Canva mede pelo "em"
// da letra. Na Poppins a linha tem 1,4x o em — por isso este fator: assim
// "tamanho 25" aqui fica igual a "tamanho 25" no Canva.
#define FATOR_FONTE 1.4f

void desenhar_texto(TipoFonte tipo, const char *texto, float x, float y, float tamanho, Color cor) {
    DrawTextEx(fontes[tipo], texto, (Vector2){ x, y }, tamanho * FATOR_FONTE, 0, cor);
}

float largura_texto(TipoFonte tipo, const char *texto, float tamanho) {
    return MeasureTextEx(fontes[tipo], texto, tamanho * FATOR_FONTE, 0).x;
}

// y para desenhar um texto de forma que ele fique centralizado verticalmente em 'centro_y'
float y_centralizado(float centro_y, float tamanho) {
    return centro_y - 0.70f * tamanho;
}

// Quantos bytes ocupa a letra UTF-8 que começa em 'c' (ã, é, ç usam 2 bytes)
static int bytes_da_letra(unsigned char c) {
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    return 4;
}

static int contar_letras(const char *s) {
    int n = 0;
    for (int i = 0; s[i] != '\0'; i += bytes_da_letra((unsigned char)s[i])) n++;
    return n;
}

#define MAX_PALAVRAS 200
#define TAM_PALAVRA  64

typedef struct {
    char texto[TAM_PALAVRA];
    int negrito;
    int linha;
    float x;       // posição x dentro da linha
    float largura;
    int letras;
} Palavra;

float desenhar_texto_rico(const char *markup, float x, float y, float largura_max,
                          float tamanho, Alinhamento alinhamento, Color cor,
                          int limite_letras, int *total_letras, TipoFonte fonte_base) {
    static Palavra p[MAX_PALAVRAS];
    int n = 0;
    int negrito = 0;

    // 1) separa o texto em palavras, guardando se cada uma está em negrito
    const char *s = markup;
    while (*s != '\0' && n < MAX_PALAVRAS) {
        while (*s == ' ') s++;
        if (*s == '\0') break;
        int k = 0;
        p[n].negrito = negrito;
        while (*s != '\0' && *s != ' ') {
            if (s[0] == '*' && s[1] == '*') {      // ** liga/desliga o negrito
                negrito = !negrito;
                s += 2;
                if (k == 0) p[n].negrito = negrito;
                continue;
            }
            if (k < TAM_PALAVRA - 1) p[n].texto[k++] = *s;
            s++;
        }
        p[n].texto[k] = '\0';
        if (k > 0) n++;
    }

    // 2) distribui as palavras em linhas que caibam em largura_max
    float espaco = largura_texto(fonte_base, " ", tamanho);
    int linha = 0;
    float cursor_x = 0;
    float larguras_linha[64] = { 0 };
    for (int i = 0; i < n; i++) {
        TipoFonte f = p[i].negrito ? FONTE_NEGRITO : fonte_base;
        p[i].largura = largura_texto(f, p[i].texto, tamanho);
        p[i].letras = contar_letras(p[i].texto);
        if (cursor_x > 0 && cursor_x + p[i].largura > largura_max) {
            linha++;
            cursor_x = 0;
        }
        if (linha > 63) linha = 63;
        p[i].linha = linha;
        p[i].x = cursor_x;
        larguras_linha[linha] = cursor_x + p[i].largura;
        cursor_x += p[i].largura + espaco;
    }

    // 3) desenha, respeitando o limite de letras (máquina de escrever)
    float altura_linha = tamanho * 1.45f;
    int letras_mostradas = 0;
    int total = 0;
    for (int i = 0; i < n; i++) total += p[i].letras + 1;
    if (total_letras != NULL) *total_letras = total;

    for (int i = 0; i < n; i++) {
        if (limite_letras >= 0 && letras_mostradas >= limite_letras) break;
        TipoFonte f = p[i].negrito ? FONTE_NEGRITO : fonte_base;
        float inicio_linha = x;
        if (alinhamento == ALINHAR_CENTRO) inicio_linha = x + (largura_max - larguras_linha[p[i].linha]) / 2.0f;
        float px = inicio_linha + p[i].x;
        float py = y + p[i].linha * altura_linha;

        if (limite_letras < 0 || letras_mostradas + p[i].letras <= limite_letras) {
            desenhar_texto(f, p[i].texto, px, py, tamanho, cor);
        } else {
            // só um pedaço da palavra
            char parcial[TAM_PALAVRA];
            int falta = limite_letras - letras_mostradas;
            int b = 0;
            for (int l = 0; l < falta && p[i].texto[b] != '\0'; l++) b += bytes_da_letra((unsigned char)p[i].texto[b]);
            memcpy(parcial, p[i].texto, b);
            parcial[b] = '\0';
            desenhar_texto(f, parcial, px, py, tamanho, cor);
        }
        letras_mostradas += p[i].letras + 1;
    }

    return (linha + 1) * altura_linha;
}

// ------------------------------------------------------------
//  FORMAS
// ------------------------------------------------------------
void desenhar_retangulo_arredondado(Rectangle r, float raio, Color cor) {
    float menor = (r.width < r.height) ? r.width : r.height;
    float arred = (menor > 0) ? (2.0f * raio / menor) : 0;
    if (arred > 1.0f) arred = 1.0f;
    DrawRectangleRounded(r, arred, 16, cor);
}

// Sombra suave: várias camadas transparentes, cada uma um pouco maior
void desenhar_sombra(Rectangle r, float raio, float espalhamento, float deslocamento_y, int opacidade) {
    int camadas = 14;
    for (int i = camadas; i >= 1; i--) {
        float e = espalhamento * i / camadas;
        Rectangle s = { r.x - e, r.y - e + deslocamento_y, r.width + 2 * e, r.height + 2 * e };
        Color c = { 0, 0, 0, (unsigned char)(opacidade / (float)camadas) };
        desenhar_retangulo_arredondado(s, raio + e, c);
    }
}

int botao(Rectangle r, const char *texto, float opacidade, Vector2 mouse) {
    int em_cima = CheckCollisionPointRec(mouse, r) && opacidade > 0.9f;
    Color fundo = em_cima ? COR_VERDE_HOVER : COR_VERDE_MEDIO;
    fundo = Fade(fundo, opacidade);
    if (em_cima) SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);

    desenhar_retangulo_arredondado(r, 12, fundo);
    float tam = 26;
    float w = largura_texto(FONTE_NEGRITO, texto, tam);
    desenhar_texto(FONTE_NEGRITO, texto, r.x + (r.width - w) / 2, y_centralizado(r.y + r.height / 2, tam), tam,
                   Fade(WHITE, opacidade));

    return em_cima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

int link_texto(const char *texto, float x_centro, float y, float tamanho, Vector2 mouse) {
    float w = largura_texto(FONTE_MEDIA, texto, tamanho);
    Rectangle r = { x_centro - w / 2, y, w, tamanho * 1.45f };
    int em_cima = CheckCollisionPointRec(mouse, r);
    Color cor = em_cima ? COR_TEXTO : COR_VERDE_HOVER;
    desenhar_texto(FONTE_MEDIA, texto, r.x, y, tamanho, cor);
    if (em_cima) {
        DrawLineEx((Vector2){ r.x, y + tamanho * 1.25f }, (Vector2){ r.x + w, y + tamanho * 1.25f }, 1.5f, cor);
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    return em_cima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// ------------------------------------------------------------
//  TECLADO
// ------------------------------------------------------------
int tecla_com_repeticao(int tecla) {
    static float segurando[512];
    static float acumulado[512];
    if (tecla < 0 || tecla >= 512) return 0;

    if (IsKeyPressed(tecla)) {
        segurando[tecla] = 0;
        acumulado[tecla] = 0;
        return 1;
    }
    if (IsKeyDown(tecla)) {
        segurando[tecla] += GetFrameTime();
        if (segurando[tecla] > 0.40f) {          // espera um pouco antes de repetir
            acumulado[tecla] += GetFrameTime();
            if (acumulado[tecla] >= 0.04f) {     // depois repete rápido
                acumulado[tecla] = 0;
                return 1;
            }
        }
    }
    return 0;
}

// ------------------------------------------------------------
//  FOGUETE (desenhado com formas, sem precisar de imagem)
// ------------------------------------------------------------
static Vector2 girar(Vector2 p, float ang, Vector2 centro) {
    float c = cosf(ang), s = sinf(ang);
    return (Vector2){ centro.x + p.x * c - p.y * s, centro.y + p.x * s + p.y * c };
}

static void triangulo(Vector2 a, Vector2 b, Vector2 c, Color cor) {
    // desenha nas duas ordens: a Raylib só mostra triângulos no sentido anti-horário
    DrawTriangle(a, b, c, cor);
    DrawTriangle(a, c, b, cor);
}

void desenhar_foguete(Vector2 centro, float angulo_graus, float tempo) {
    float a = angulo_graus * DEG2RAD;
    float esc = 1.1f;
#define P(x, y) girar((Vector2){ (x) * esc, (y) * esc }, a, centro)

    // chama (pisca)
    float chama = 9 + 4 * sinf(tempo * 30.0f);
    triangulo(P(-13, -5), P(-13, 5), P(-13 - chama, 0), COR_CHAMA);
    triangulo(P(-13, -3), P(-13, 3), P(-13 - chama * 0.55f, 0), (Color){ 255, 214, 120, 255 });

    // aletas
    triangulo(P(-11, -6), P(-17, -13), P(-3, -6), COR_TEXTO);
    triangulo(P(-11, 6), P(-17, 13), P(-3, 6), COR_TEXTO);

    // corpo
    Vector2 corpo[6] = { P(19, 0), P(10, -7), P(-13, -7), P(-13, 7), P(10, 7), P(19, 0) };
    Vector2 meio = P(0, 0);
    for (int i = 0; i < 5; i++) triangulo(meio, corpo[i], corpo[i + 1], COR_VERDE_CLARO);
    for (int i = 0; i < 5; i++) DrawLineEx(corpo[i], corpo[i + 1], 2.6f, COR_TEXTO);

    // janelinha
    Vector2 janela = P(3, 0);
    DrawCircleV(janela, 3.8f * esc, COR_TEXTO);
    DrawCircleV(janela, 2.6f * esc, WHITE);
#undef P
}

// ------------------------------------------------------------
//  EXPLOSÃO + LETRA VOANDO
// ------------------------------------------------------------
#define MAX_PARTICULAS 120
#define MAX_LETRAS     16

typedef struct { Vector2 pos, vel; float vida, vida_total, raio; Color cor; } Particula;
typedef struct { Vector2 pos, vel; float vida, giro, angulo; char letra[2]; } LetraVoando;
typedef struct { Vector2 pos; float vida; } Onda;

static Particula particulas[MAX_PARTICULAS];
static LetraVoando letras[MAX_LETRAS];
static Onda ondas[MAX_LETRAS];

void limpar_efeitos(void) {
    memset(particulas, 0, sizeof(particulas));
    memset(letras, 0, sizeof(letras));
    memset(ondas, 0, sizeof(ondas));
}

static float aleatorio(float min, float max) {
    return min + (max - min) * (GetRandomValue(0, 10000) / 10000.0f);
}

void criar_explosao(Vector2 pos, char letra) {
    Color cores[3] = { COR_CHAMA, COR_VERDE_MEDIO, COR_TEXTO };
    int criadas = 0;
    for (int i = 0; i < MAX_PARTICULAS && criadas < 18; i++) {
        if (particulas[i].vida > 0) continue;
        float ang = aleatorio(0, 2 * PI);
        float vel = aleatorio(80, 260);
        particulas[i] = (Particula){ pos, { cosf(ang) * vel, sinf(ang) * vel }, 0, 0, aleatorio(2.5f, 6), cores[criadas % 3] };
        particulas[i].vida_total = aleatorio(0.35f, 0.7f);
        particulas[i].vida = particulas[i].vida_total;
        criadas++;
    }
    for (int i = 0; i < MAX_LETRAS; i++) {
        if (letras[i].vida > 0) continue;
        letras[i] = (LetraVoando){ pos, { aleatorio(-120, 120), aleatorio(-320, -220) }, 1.0f, aleatorio(-400, 400), 0, { letra, '\0' } };
        break;
    }
    for (int i = 0; i < MAX_LETRAS; i++) {
        if (ondas[i].vida > 0) continue;
        ondas[i] = (Onda){ pos, 0.4f };
        break;
    }
}

void atualizar_e_desenhar_efeitos(float dt) {
    for (int i = 0; i < MAX_LETRAS; i++) {
        if (ondas[i].vida <= 0) continue;
        ondas[i].vida -= dt;
        float t = 1 - ondas[i].vida / 0.4f;
        DrawRing(ondas[i].pos, 6 + 34 * t, 10 + 36 * t, 0, 360, 32, Fade(COR_CHAMA, 0.7f * (1 - t)));
    }
    for (int i = 0; i < MAX_PARTICULAS; i++) {
        Particula *p = &particulas[i];
        if (p->vida <= 0) continue;
        p->vida -= dt;
        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;
        p->vel.x *= 0.92f;
        p->vel.y *= 0.92f;
        DrawCircleV(p->pos, p->raio, Fade(p->cor, p->vida / p->vida_total));
    }
    for (int i = 0; i < MAX_LETRAS; i++) {
        LetraVoando *l = &letras[i];
        if (l->vida <= 0) continue;
        l->vida -= dt;
        l->vel.y += 900 * dt;    // gravidade
        l->pos.x += l->vel.x * dt;
        l->pos.y += l->vel.y * dt;
        l->angulo += l->giro * dt;
        DrawTextPro(fonte(FONTE_SEMIBOLD), l->letra, l->pos, (Vector2){ 7, 20 }, l->angulo, 24 * FATOR_FONTE, 0,
                    Fade(COR_TEXTO, l->vida > 0 ? l->vida : 0));
    }
}