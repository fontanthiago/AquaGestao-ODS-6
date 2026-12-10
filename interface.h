/* interface.h - menus e telas do sistema de agua (terminal)
 *
 * RECURSO AVANCADO ESCOLHIDO: vetor de ponteiros para funcoes (tabela de despacho)
 * ------------------------------------------------------------------------------
 * Cada menu e um vetor de ItemMenu {titulo, ponteiro para a funcao que executa}.
 * Uma unica funcao, executarMenu(), desenha qualquer menu e chama a opcao
 * escolhida com  itens[opcao - 1].acao(sistema)  - sem if/else nem switch gigante.
 *
 * Por que isso e melhor:
 *   - adicionar uma opcao = acrescentar UMA linha no vetor (titulo + funcao);
 *   - o mesmo executarMenu() serve para o menu principal e para todos os submenus
 *     (um submenu e so uma acao que chama executarMenu() com outro vetor);
 *   - titulo e funcao ficam juntos, entao nao da para o texto do menu ficar
 *     desalinhado da opcao que ele executa;
 *   - o mesmo tipo (AcaoMenu) e reaproveitado nos argumentos de linha de comando
 *     (argc/argv), onde cada --opcao tambem aponta para uma funcao.
 * Ponteiros para funcao tambem aparecem em qsort() (comparador do relatorio de
 * ordens pendentes).
 */

#ifndef INTERFACE_H
#define INTERFACE_H

#include "estruturas.h"

/* tipo "funcao que recebe o sistema e nao retorna nada" */
typedef void (*AcaoMenu)(SistemaAgua *sistema);

typedef struct {
    const char *titulo;
    AcaoMenu    acao;
} ItemMenu;

/* desenha o menu e fica executando a opcao escolhida ate o usuario voltar (0) */
void executarMenu(const char *titulo, const ItemMenu *itens, int quantidade,
                  const char *rotuloSaida, SistemaAgua *sistema);

void menuPrincipal(SistemaAgua *sistema);

/* trata argc/argv: retorna 0 se nao veio argumento (abrir o menu),
   1 se executou comandos (--resumo etc.) e o programa deve encerrar,
   -1 se veio opcao desconhecida */
int processarArgumentos(int argc, char *argv[], SistemaAgua *sistema);

#endif
