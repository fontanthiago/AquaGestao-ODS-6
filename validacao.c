/* validacao.c - leitura segura do teclado e validacao das entradas */

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "validacao.h"

#define TAM_LINHA 512

static int entradaEncerrada = 0;

int entradaFoiEncerrada(void)
{
    return entradaEncerrada;
}

/* ---------- apoio ---------- */

/* joga fora o que sobrou da linha (quando o usuario digitou mais do que cabe) */
static void descartarResto(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/* tira espacos do comeco e do fim */
static void aparar(char *s)
{
    size_t ini = 0, fim = strlen(s);

    while (fim > 0 && isspace((unsigned char)s[fim - 1]))
        fim--;
    s[fim] = '\0';

    while (s[ini] != '\0' && isspace((unsigned char)s[ini]))
        ini++;
    if (ini > 0)
        memmove(s, s + ini, strlen(s + ini) + 1);
}

static int igualIgnorandoCaixa(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/* mostra o prompt e le uma linha. *truncada = 1 se a linha era maior que o buffer */
static int lerCampo(const char *prompt, char *destino, size_t tamanho, int *truncada)
{
    size_t n;

    *truncada = 0;
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(destino, (int)tamanho, stdin) == NULL) {
        entradaEncerrada = 1;
        destino[0] = '\0';
        return ENTRADA_EOF;
    }

    n = strlen(destino);
    if (n > 0 && destino[n - 1] == '\n') {
        destino[n - 1] = '\0';
    } else if (n == tamanho - 1) {
        *truncada = 1;          /* nao coube: sobrou texto no teclado */
        descartarResto();
    }

    aparar(destino);
    if (strcmp(destino, "/c") == 0 || strcmp(destino, "/C") == 0)
        return ENTRADA_CANCELADA;
    return ENTRADA_OK;
}

/* monta "  Rotulo (faixa) [atual]: " */
static void montarPrompt(char *saida, size_t tam, const char *rotulo,
                         const char *faixa, const char *atual, ModoEntrada modo)
{
    if (modo == ENTRADA_MANTER)
        snprintf(saida, tam, "  %s%s [%s]: ", rotulo, faixa, atual);
    else
        snprintf(saida, tam, "  %s%s: ", rotulo, faixa);
}

/* 12.50 -> "12.5" , 1000000 -> "1000000" */
static void formatarDecimal(double v, char *saida, size_t tam)
{
    char *p;

    snprintf(saida, tam, "%.2f", v);
    p = saida + strlen(saida);
    while (p > saida && *(p - 1) == '0') *--p = '\0';
    if (p > saida && *(p - 1) == '.') *--p = '\0';
}

/* ---------- conversoes puras ---------- */

int converterInteiro(const char *texto, int minimo, int maximo, int *saida)
{
    char *fim;
    long v;

    if (texto == NULL || saida == NULL || texto[0] == '\0')
        return 0;

    errno = 0;
    v = strtol(texto, &fim, 10);
    if (fim == texto || errno == ERANGE)
        return 0;
    while (isspace((unsigned char)*fim))
        fim++;
    if (*fim != '\0')
        return 0;                       /* sobrou lixo: "12abc" */

    if (v < minimo || v > maximo)
        return 0;

    *saida = (int)v;
    return 1;
}

int converterDecimal(const char *texto, double minimo, double maximo, double *saida)
{
    char copia[64];
    char *fim;
    double v;
    size_t i, n;

    if (texto == NULL || saida == NULL)
        return 0;

    n = strlen(texto);
    if (n == 0 || n >= sizeof(copia))
        return 0;

    /* so deixa passar digitos, sinal, ponto/virgula e expoente.
       Isso barra "nan", "inf" e hexadecimal, que o strtod aceitaria */
    for (i = 0; i < n; i++) {
        char c = texto[i];
        if (c == ',') c = '.';          /* 5,5 -> 5.5 */
        if (!(isdigit((unsigned char)c) || c == '.' || c == '-' ||
              c == '+' || c == 'e' || c == 'E'))
            return 0;
        copia[i] = c;
    }
    copia[n] = '\0';

    errno = 0;
    v = strtod(copia, &fim);
    if (fim == copia || *fim != '\0' || errno == ERANGE || !isfinite(v))
        return 0;

    if (v < minimo || v > maximo)
        return 0;

    *saida = v;
    return 1;
}

int validarData(const char *texto)
{
    static const int diasDoMes[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int i, dia, mes, ano, maxDia;

    if (texto == NULL || strlen(texto) != 10)
        return 0;

    for (i = 0; i < 10; i++) {
        if (i == 2 || i == 5) {
            if (texto[i] != '/') return 0;
        } else if (!isdigit((unsigned char)texto[i])) {
            return 0;
        }
    }

    dia = (texto[0] - '0') * 10 + (texto[1] - '0');
    mes = (texto[3] - '0') * 10 + (texto[4] - '0');
    ano = (texto[6] - '0') * 1000 + (texto[7] - '0') * 100 +
          (texto[8] - '0') * 10   + (texto[9] - '0');

    if (ano < 1900 || ano > 2100 || mes < 1 || mes > 12 || dia < 1)
        return 0;

    maxDia = diasDoMes[mes - 1];
    if (mes == 2 && ((ano % 4 == 0 && ano % 100 != 0) || ano % 400 == 0))
        maxDia = 29;                    /* ano bissexto */

    return dia <= maxDia;
}

/* ---------- leitura do teclado ---------- */

int lerInteiro(const char *rotulo, int minimo, int maximo, int *valor, ModoEntrada modo)
{
    char buf[64], prompt[200], faixa[48], atual[24];
    int truncada, r, tmp;

    if (rotulo == NULL || valor == NULL || minimo > maximo)
        return ENTRADA_EOF;

    if (maximo == 2147483647)
        snprintf(faixa, sizeof(faixa), " (>= %d)", minimo);
    else
        snprintf(faixa, sizeof(faixa), " (%d a %d)", minimo, maximo);
    snprintf(atual, sizeof(atual), "%d", *valor);
    montarPrompt(prompt, sizeof(prompt), rotulo, faixa, atual, modo);

    for (;;) {
        r = lerCampo(prompt, buf, sizeof(buf), &truncada);
        if (r != ENTRADA_OK)
            return r;

        if (buf[0] == '\0' && modo == ENTRADA_MANTER)
            return ENTRADA_OK;

        if (!truncada && converterInteiro(buf, minimo, maximo, &tmp)) {
            *valor = tmp;
            return ENTRADA_OK;
        }
        printf("  Valor invalido: digite um numero inteiro entre %d e %d.\n", minimo, maximo);
    }
}

int lerDecimal(const char *rotulo, float minimo, float maximo, float *valor, ModoEntrada modo)
{
    char buf[64], prompt[200], faixa[64], atual[32], a[24], b[24];
    int truncada, r;
    double tmp;

    if (rotulo == NULL || valor == NULL || minimo > maximo)
        return ENTRADA_EOF;

    formatarDecimal(minimo, a, sizeof(a));
    formatarDecimal(maximo, b, sizeof(b));
    if (maximo >= 1.0e9f)
        snprintf(faixa, sizeof(faixa), " (>= %s)", a);
    else
        snprintf(faixa, sizeof(faixa), " (%s a %s)", a, b);
    formatarDecimal(*valor, atual, sizeof(atual));
    montarPrompt(prompt, sizeof(prompt), rotulo, faixa, atual, modo);

    for (;;) {
        r = lerCampo(prompt, buf, sizeof(buf), &truncada);
        if (r != ENTRADA_OK)
            return r;

        if (buf[0] == '\0' && modo == ENTRADA_MANTER)
            return ENTRADA_OK;

        if (!truncada && converterDecimal(buf, minimo, maximo, &tmp)) {
            *valor = (float)tmp;
            return ENTRADA_OK;
        }
        printf("  Valor invalido: digite um numero entre %s e %s (use ponto ou virgula).\n", a, b);
    }
}

int lerTexto(const char *rotulo, char *destino, size_t tamanho, ModoEntrada modo)
{
    char buf[TAM_LINHA], prompt[TAM_LINHA];
    int truncada, r;

    if (rotulo == NULL || destino == NULL || tamanho < 2)
        return ENTRADA_EOF;

    snprintf(prompt, sizeof(prompt), "  %s", rotulo);
    if (modo == ENTRADA_MANTER)
        snprintf(prompt + strlen(prompt), sizeof(prompt) - strlen(prompt), " [%.60s]", destino);
    strncat(prompt, ": ", sizeof(prompt) - strlen(prompt) - 1);

    for (;;) {
        r = lerCampo(prompt, buf, sizeof(buf), &truncada);
        if (r != ENTRADA_OK)
            return r;

        if (buf[0] == '\0') {
            if (modo == ENTRADA_MANTER)
                return ENTRADA_OK;
            printf("  Campo obrigatorio: digite algum texto.\n");
        } else if (truncada || strlen(buf) >= tamanho) {
            printf("  Texto muito longo: maximo de %zu caracteres.\n", tamanho - 1);
        } else {
            memcpy(destino, buf, strlen(buf) + 1);
            return ENTRADA_OK;
        }
    }
}

int lerData(const char *rotulo, char *destino, size_t tamanho, ModoEntrada modo)
{
    char buf[64], prompt[200];
    int truncada, r;

    if (rotulo == NULL || destino == NULL || tamanho < 11)
        return ENTRADA_EOF;

    montarPrompt(prompt, sizeof(prompt), rotulo, " (dd/mm/aaaa)", destino, modo);

    for (;;) {
        r = lerCampo(prompt, buf, sizeof(buf), &truncada);
        if (r != ENTRADA_OK)
            return r;

        if (buf[0] == '\0' && modo == ENTRADA_MANTER)
            return ENTRADA_OK;

        if (!truncada && validarData(buf)) {
            memcpy(destino, buf, 11);
            return ENTRADA_OK;
        }
        printf("  Data invalida: use dd/mm/aaaa com uma data que exista (ex.: 09/12/2026).\n");
    }
}

int lerSimNao(const char *rotulo, int *valor, ModoEntrada modo)
{
    char buf[32], prompt[200];
    int truncada, r;

    if (rotulo == NULL || valor == NULL)
        return ENTRADA_EOF;

    montarPrompt(prompt, sizeof(prompt), rotulo, " (s/n)", *valor ? "s" : "n", modo);

    for (;;) {
        r = lerCampo(prompt, buf, sizeof(buf), &truncada);
        if (r != ENTRADA_OK)
            return r;

        if (buf[0] == '\0' && modo == ENTRADA_MANTER)
            return ENTRADA_OK;

        if (!truncada) {
            if (igualIgnorandoCaixa(buf, "s") || igualIgnorandoCaixa(buf, "sim") || strcmp(buf, "1") == 0) {
                *valor = 1;
                return ENTRADA_OK;
            }
            if (igualIgnorandoCaixa(buf, "n") || igualIgnorandoCaixa(buf, "nao") || strcmp(buf, "0") == 0) {
                *valor = 0;
                return ENTRADA_OK;
            }
        }
        printf("  Resposta invalida: digite s ou n.\n");
    }
}

int confirmar(const char *pergunta)
{
    int resposta = 0;
    char rotulo[200];

    snprintf(rotulo, sizeof(rotulo), "%s", pergunta != NULL ? pergunta : "Confirma?");
    if (lerSimNao(rotulo, &resposta, ENTRADA_OBRIGATORIA) != ENTRADA_OK)
        return 0;
    return resposta;
}
