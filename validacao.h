/* validacao.h - leitura segura do teclado e validacao das entradas
 *
 * Nenhuma funcao daqui usa scanf: tudo e lido com fgets e convertido com
 * strtol/strtod, entao digitar letra num campo numerico, deixar vazio ou
 * passar do tamanho nao trava nem estraga o buffer do teclado.
 *
 * Em qualquer campo o usuario pode digitar /c para cancelar a operacao.
 */

#ifndef VALIDACAO_H
#define VALIDACAO_H

#include <stddef.h>

/* retorno das funcoes de leitura */
typedef enum {
    ENTRADA_EOF       = -1,   /* o teclado/arquivo de entrada acabou */
    ENTRADA_CANCELADA =  0,   /* usuario digitou /c */
    ENTRADA_OK        =  1
} ResultadoEntrada;

/* ENTRADA_MANTER: Enter sem digitar nada mantem o valor que ja esta na variavel
   (usado nas telas de alteracao e nos valores padrao) */
typedef enum {
    ENTRADA_OBRIGATORIA = 0,
    ENTRADA_MANTER      = 1
} ModoEntrada;

/* ---------- conversoes puras (nao leem do teclado, da pra testar sozinhas) ---------- */
int converterInteiro(const char *texto, int minimo, int maximo, int *saida);
int converterDecimal(const char *texto, double minimo, double maximo, double *saida);  /* aceita 5,5 e 5.5 */
int validarData(const char *texto);                                                    /* dd/mm/aaaa */

/* ---------- leitura do teclado (repetem a pergunta ate o valor ser valido) ---------- */
int lerInteiro(const char *rotulo, int minimo, int maximo, int *valor, ModoEntrada modo);
int lerDecimal(const char *rotulo, float minimo, float maximo, float *valor, ModoEntrada modo);
int lerTexto(const char *rotulo, char *destino, size_t tamanho, ModoEntrada modo);
int lerData(const char *rotulo, char *destino, size_t tamanho, ModoEntrada modo);   /* tamanho >= 11 */
int lerSimNao(const char *rotulo, int *valor, ModoEntrada modo);                    /* 1 = sim, 0 = nao */

/* pergunta s/n e devolve 1 so se for "sim" (EOF e /c contam como nao) */
int confirmar(const char *pergunta);

/* 1 se o teclado/arquivo de entrada ja acabou (o menu usa para encerrar) */
int entradaFoiEncerrada(void);

#endif
