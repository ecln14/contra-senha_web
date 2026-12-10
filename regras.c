// includes
#include "regras.h"
#include <stdio.h> 
#include <stdlib.h>
#include <string.h>
#include <ctype.h> // pra ver o caractere especial
#include <time.h>  // pra saber o dia de hoje (regra 7)

//INÍCIO DO CÓDIGO:

// função pra alocar e preencher ID e descrição das regras
Regra* criar_regra(int id, const char *descricao, FuncaoValidadora funcao) {
    Regra *nova = (Regra *) malloc(sizeof(Regra));
    if (nova == NULL) return NULL;

    nova->id = id;
    strncpy(nova->descricao, descricao, sizeof(nova->descricao) - 1);
    nova->descricao[sizeof(nova->descricao) - 1] = '\0';
    nova->cumprida = 0;
    nova->ativa = (id == 1) ? 1 : 0;
    nova->validar = funcao;
    nova->next = NULL;

    return nova;
}

//REGRAS

// Regra 1: "Sua senha deve conter todas as vogais"
// quando virar 1, ele entende que a vogal foi digitada!!
int validar_regra_1(const char *senha) {
    int a = 0, e = 0, i = 0, o = 0, u = 0;
    for (int idx = 0; senha[idx] != '\0'; idx++) { 
        char c = senha[idx];
        if (c == 'a' || c == 'A') a = 1;
        if (c == 'e' || c == 'E') e = 1;
        if (c == 'i' || c == 'I') i = 1;
        if (c == 'o' || c == 'O') o = 1;
        if (c == 'u' || c == 'U') u = 1;
    }
    return (a && e && i && o && u);
}

// Regra 2: "Sua senha deve conter pelo menos um numero"
// quando identificar um numero, vira 1
int validar_regra_2(const char *senha) {
    for (int idx = 0; senha[idx] != '\0'; idx++) {
        char c = senha[idx];
        if (c == '1') return 1;
        if (c == '2') return 1;
        if (c == '3') return 1;
        if (c == '4') return 1;
        if (c == '5') return 1;
        if (c == '6') return 1;
        if (c == '7') return 1;
        if (c == '8') return 1;
        if (c == '9') return 1;
        if (c == '0') return 1;
    }
    return 0;
}
// Regra 3: "Sua senha deve conter ao menos um caractere especial (!, @, #...)" 
// mesma coisa, vira 1 quando for satisfeita
int validar_regra_3(const char *senha) {
    for (int idx = 0; senha[idx] != '\0'; idx++) {
        if (isalnum(senha[idx]) == 0 && senha[idx] != ' ') {
            return 1;
        }
    }
    return 0;
}

// Regra 4: "Sua senha deve conter ao menos uma letra maiúscula"
int validar_regra_4(const char *senha) {
    for (int idx = 0; senha[idx] != '\0'; idx++) {
        if (isupper(senha[idx]) != 0) {
            return 1;
        }
    }
    return 0;
}
// Regra 5: "espelhar os últimos dois caracteres"; 
int validar_regra_5(const char *senha) {
    int len = strlen(senha);

    if (len < 2) {
        return 0;
    }

    if (senha[0] == senha[len - 1] && senha[1] == senha[len - 2]) {
        return 1;
    } else {
        return 0;
    }
}

// funções para as regras 6 7 e 8
void converter_minusculas(char *senha) {
    for (int i = 0; senha[i] != '\0'; i++) {
        if (senha[i] >= 'A' && senha[i] <= 'Z') {
            senha[i] = senha[i] + 32;
        }
    }
}

//funcao pra procurar a palavra direto
int contem_palavra(const char *senha, const char *palavra) {
    char senha_tolower[100];
    strncpy(senha_tolower, senha, sizeof(senha_tolower) - 1);
    senha_tolower[sizeof(senha_tolower) - 1] = '\0';
    converter_minusculas(senha_tolower);

    if (strstr(senha_tolower, palavra) != NULL) {
        return 1;
    }
    return 0;
}

// Regra 6: "Sua senha deve conter o nome de um planeta do Sistema Solar"
int validar_regra_6(const char *senha) {
    const char *planetas[8] = { "mercurio", "venus", "terra", "marte",
                                "jupiter", "saturno", "urano", "netuno" };
    for (int i = 0; i < 8; i++) {
        if (contem_palavra(senha, planetas[i])) {
            return 1;
        }
    }
    return 0;
}

// Regra 7: "Sua senha deve conter o dia de hoje em algarismos romanos"
// O dia é pego do relógio do computador, então muda todo dia.
int validar_regra_7(const char *senha) {
    time_t agora = time(NULL);
    struct tm *hoje = localtime(&agora);
    int dia = hoje->tm_mday;   // de 1 a 31

    // monta o número romano (em minúsculas), ex.: 24 -> "xxiv"
    char romano[10] = "";
    while (dia >= 10) { strcat(romano, "x");  dia -= 10; }
    if (dia == 9)     { strcat(romano, "ix"); dia -= 9; }
    if (dia >= 5)     { strcat(romano, "v");  dia -= 5; }
    if (dia == 4)     { strcat(romano, "iv"); dia -= 4; }
    while (dia >= 1)  { strcat(romano, "i");  dia -= 1; }

    if (contem_palavra(senha, romano)) {
        return 1;
    }
    return 0;
}

// Regra 8: "Sua senha deve conter o nome da melhor matéria de CC"
int validar_regra_8(const char *senha) {
    if (contem_palavra(senha, "pif")) {
        return 1;
    }
    return 0;
}


// Regra 9: "A soma dos algarismos da sua senha deve ser igual a 25"
int validar_regra_9(const char *senha) {
    int soma = 0;
    for (int i = 0; senha[i] != '\0'; i++) {
        char c = senha[i];
        if (c >= '0' && c <= '9') {
            soma = soma + (c - '0');
        }
    }
    if (soma == 25) {
        return 1;
    }
    return 0;
}

// função que vale para a 10 e 11
// eu acho que dá pra usar essa que eu escrevi pra as regras 6, 7 e 8, depois mostro a vcs
int tem_palavra(const char *senha, const char *palavra) {
    int len_senha = strlen(senha);
    int len_palavra = strlen(palavra);
    for (int i = 0; i + len_palavra <= len_senha; i++) {
        int igual = 1;
        for (int j = 0; j < len_palavra; j++) {
            char c = senha[i + j];
            if (c >= 'A' && c <= 'Z') {
                c = c + 32;
            }
            if (c != palavra[j]) {
                igual = 0;
                break;
            }
        }
        if (igual == 1) {
            return 1;
        }
    }
    return 0;
}

// Regra 10: "Sua senha deve conter um mês do ano"
int validar_regra_10(const char *senha) {
    const char *meses[12] = { "janeiro", "fevereiro", "marco", "abril", "maio", "junho",
                              "julho", "agosto", "setembro", "outubro", "novembro", "dezembro" };
    for (int i = 0; i < 12; i++) {
        if (tem_palavra(senha, meses[i])) {
            return 1;
        }
    }
    return 0;
}

// Regra 11: "Sua senha deve conter um país que começa com 'M'"
int validar_regra_11(const char *senha) {
    if (tem_palavra(senha, "mexico") || tem_palavra(senha, "marrocos") ||
        tem_palavra(senha, "madagascar") || tem_palavra(senha, "malasia") ||
        tem_palavra(senha, "maldivas") || tem_palavra(senha, "malaui") ||
        tem_palavra(senha, "mali") || tem_palavra(senha, "malta") ||
        tem_palavra(senha, "mauricio") || tem_palavra(senha, "mauritania") ||
        tem_palavra(senha, "micronesia") || tem_palavra(senha, "mianmar") ||
        tem_palavra(senha, "monaco") || tem_palavra(senha, "mongolia") ||
        tem_palavra(senha, "montenegro") || tem_palavra(senha, "mozambique") ||
        tem_palavra(senha, "mocambique") || tem_palavra(senha, "macedonia")) {
        return 1;
    }
    return 0;
}

// Regra 12: "Ops! Sua senha deve ter, no máximo, 50 caracteres"
int validar_regra_12(const char *senha) {
    int tam = 0;
    while (senha[tam] != '\0') {
        tam++;
    }
    if (tam > 0 && tam <= 50) {
        return 1;
    }
    return 0;
}

// Insere um novo nó de regra no final da lista encadeada
void adicionar_regra(Regra **head, int id, const char *descricao, FuncaoValidadora funcao) {
    Regra *nova = criar_regra(id, descricao, funcao); 
    if (nova == NULL) return; 

    if (*head == NULL) { 
        *head = nova; 
    } else { 
        Regra *atual = *head; 
        while (atual->next != NULL) atual = atual->next; 
        atual->next = nova;
    }
}
//CARREGAR REGRAS:

Regra* carregar_todas_as_regras() {
    Regra *head = criar_regra(1, "Sua senha deve conter todas as vogais", validar_regra_1);
    Regra *atual = head;
    // conectando os nós adicionando todas as outras regras 
    atual->next = criar_regra(2, "Sua senha deve conter ao menos um número", validar_regra_2);
    atual = atual->next;
    atual->next = criar_regra(3, "Sua senha deve conter ao menos um caractere especial (!, @, #...)", validar_regra_3);
    atual = atual->next;
    atual->next = criar_regra(4, "Sua senha deve conter ao menos uma letra maiúscula", validar_regra_4);
    atual = atual->next;
    atual->next = criar_regra(5, "Os dois últimos caracteres devem ser iguais aos dois primeiros, mas invertidos", validar_regra_5);
    atual = atual->next;
    atual->next = criar_regra(6, "Sua senha deve conter o nome de um planeta do Sistema Solar", validar_regra_6);
    atual = atual->next;
    atual->next = criar_regra(7, "Sua senha deve conter o dia de hoje em algarismos romanos", validar_regra_7);
    atual = atual->next;
    atual->next = criar_regra(8, "Sua senha deve conter o nome da melhor matéria de CC", validar_regra_8);
    atual = atual->next;
    atual->next = criar_regra(9, "A soma dos algarismos da sua senha deve ser igual a 25", validar_regra_9);
    atual = atual->next;
    atual->next = criar_regra(10, "Sua senha deve conter um mês do ano", validar_regra_10);
    atual = atual->next;
    atual->next = criar_regra(11, "Sua senha deve conter um país que começa com 'M'", validar_regra_11);
    atual = atual->next;
    atual->next = criar_regra(12, "Ops! Sua senha deve ter, no máximo, 50 caracteres", validar_regra_12);
    atual = atual->next;
    return head;
}
// verifica se todoas a regras ativias estao sendo executadas corretamente 
int validar_regras_ativas(Regra *head, const char *senha) {
    Regra *atual = head;
    int todas_ok = 1;
    while (atual != NULL && atual->ativa == 1) {
        if (atual->validar != NULL) {
            atual->cumprida = atual->validar(senha);
        }
        if (atual->cumprida == 0) {
            todas_ok = 0;
        }
        atual = atual->next;
    }
    return todas_ok;
}

void desbloquear_proxima_regra(Regra *head) {
    Regra *atual = head;
    while (atual != NULL && atual->ativa == 1) {
        if (atual->next != NULL && atual->next->ativa == 0) { 
            atual->next->ativa = 1;
            break;
        }
        atual = atual->next;
    }
}

void exibir_regras(Regra *head) {
    Regra *atual = head;
    int pendentes = 0;
    printf("\n");
    while (atual != NULL) {
        if (atual->ativa && !atual->cumprida) {
            pendentes++;
            printf("Regra %2d: %-95s\n", atual->id, atual->descricao);
        }
        atual = atual->next;
    }
    if (pendentes == 0) {
        printf("Todas as regras do jogo foram cumpridas!\n");
    }
}

void liberar_lista_regras(Regra **head) {
    Regra *atual = *head;
    while (atual != NULL) {
        Regra *temp = atual;
        atual = atual->next;
        free(temp);
    }
    *head = NULL;
}