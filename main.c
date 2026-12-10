/* main.c - menu de console do sistema de saneamento (ODS 8) */
#include "saneamento.h"      /* Parte 1 */
#include "persistencia.h"     /* Parte 2 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void ler_linha(const char *msg, char *buf, size_t n)
{
    printf("%s", msg);
    if (fgets(buf, (int)n, stdin) == NULL) { buf[0] = '\0'; return; }
    buf[strcspn(buf, "\r\n")] = '\0';
}

static int ler_int(const char *msg)
{
    char b[64];
    ler_linha(msg, b, sizeof b);
    return (int)strtol(b, NULL, 10);
}

static double ler_double(const char *msg)
{
    char b[64];
    ler_linha(msg, b, sizeof b);
    return strtod(b, NULL);
}

static void menu_disco(Sistema *s)
{
    if (!sistema_salvar(s)) { puts("Falha ao sincronizar com o disco."); return; }
    puts("\n-- Acesso direto ao disco (estacoes.dat) --");
    puts("1 Buscar estacao | 2 Editar capacidade | 3 Excluir estacao do arquivo");
    int op = ler_int("Opcao: "), id = ler_int("ID da estacao: ");
    EstacaoTratamento e;
    long pos = 0;

    if (!disco_buscar(ARQ_ESTACOES, sizeof e, id, &e, &pos)) { puts("Nao encontrada no arquivo."); return; }
    if (op == 1) {
        printf("Encontrada no byte %ld: %s (%s), %.0f m3/dia\n", pos, e.nome, e.bairro, e.capacidade_m3_dia);
    } else if (op == 2) {
        e.capacidade_m3_dia = ler_double("Nova capacidade (m3/dia): ");
        puts(e.capacidade_m3_dia > 0 && disco_editar(ARQ_ESTACOES, sizeof e, id, &e)
             ? "Registro atualizado em disco." : "Valor invalido ou falha ao gravar.");
    } else if (op == 3) {
        puts(disco_excluir(ARQ_ESTACOES, sizeof e, id) ? "Registro excluido do arquivo." : "Falha ao excluir.");
    }
    if (!sistema_carregar(s)) puts("Aviso: falha ao recarregar dados do disco.");
}

int main(void)
{
    Sistema s;
    if (!sistema_iniciar(&s)) { fputs("Sem memoria.\n", stderr); return 1; }
    if (!sistema_carregar(&s)) fputs("Aviso: arquivos corrompidos, iniciando vazio.\n", stderr);

    int op;
    do {
        puts("\n===== Saneamento e Gestao de Agua (ODS 8) =====");
        puts(" 1 Cadastrar estacao        6 Concluir OS");
        puts(" 2 Cadastrar trabalhador    7 Listar tudo");
        puts(" 3 Registrar qualidade      8 Relatorio ODS 8");
        puts(" 4 Abrir ordem de servico   9 Remover estacao");
        puts(" 5 Atribuir OS             10 Acesso direto ao disco");
        puts(" 0 Salvar e sair");
        op = ler_int("Opcao: ");

        char a[TAM_NOME], b[TAM_NOME];
        switch (op) {
        case 1:
            ler_linha("Nome: ", a, sizeof a);
            ler_linha("Bairro: ", b, sizeof b);
            printf(estacao_adicionar(&s, a, b, ler_double("Capacidade (m3/dia): "))
                   ? "Estacao cadastrada.\n" : "Dados invalidos.\n");
            break;
        case 2: {
            ler_linha("Nome: ", a, sizeof a);
            ler_linha("Funcao: ", b, sizeof b);
            int carga = ler_int("Carga semanal (h): ");
            int epi = ler_int("EPI em dia? (1/0): ");
            int trein = ler_int("Treinamento de seguranca em dia? (1/0): ");
            int jovem = ler_int("Jovem aprendiz? (1/0): ");
            printf(trabalhador_adicionar(&s, a, b, carga, epi, trein, jovem)
                   ? "Trabalhador cadastrado.\n" : "Dados invalidos.\n");
            break;
        }
        case 3: {
            int id = ler_int("ID da estacao: ");
            ler_linha("Data (AAAA-MM-DD): ", a, sizeof a);
            double ph = ler_double("pH: "), tu = ler_double("Turbidez (NTU): "), cl = ler_double("Cloro (mg/L): ");
            int col = ler_int("Coliformes (0 = ausente): "), os = 0;
            int rid = registro_adicionar(&s, id, a, ph, tu, cl, col, &os);
            if (!rid) puts("Dados invalidos ou estacao inexistente.");
            else if (os) printf("Registro #%d REPROVADO -> OS #%d aberta automaticamente.\n", rid, os);
            else printf("Registro #%d aprovado.\n", rid);
            break;
        }
        case 4: {
            int est = ler_int("ID da estacao: ");
            ler_linha("Descricao: ", a, sizeof a);
            int pr = ler_int("Prioridade (1 baixa, 2 media, 3 alta): ");
            printf(ordem_criar(&s, est, a, pr, ler_double("Horas estimadas: "))
                   ? "OS criada.\n" : "Dados invalidos.\n");
            break;
        }
        case 5: {
            int os = ler_int("ID da OS: ");
            int r = ordem_atribuir(&s, os, ler_int("ID do trabalhador: "));
            puts(r == 1 ? "OS atribuida." :
                 r == -1 ? "Trabalhador inapto (EPI, treinamento ou jornada)." : "IDs invalidos.");
            break;
        }
        case 6:
            puts(ordem_concluir(&s, ler_int("ID da OS: ")) ? "OS concluida." : "OS nao encontrada.");
            break;
        case 7:
            puts("\n-- Estacoes --");      listar_estacoes(&s);
            puts("\n-- Trabalhadores --"); listar_trabalhadores(&s);
            puts("\n-- Qualidade --");     listar_registros(&s);
            puts("\n-- Ordens --");        listar_ordens(&s);
            break;
        case 8: relatorio_ods8(&s); break;
        case 9:
            puts(estacao_remover(&s, ler_int("ID da estacao: ")) ? "Estacao e dados vinculados removidos."
                                                                : "Estacao nao encontrada.");
            break;
        case 10: menu_disco(&s); break;
        case 0: break;
        default: puts("Opcao invalida.");
        }
    } while (op != 0);

    puts(sistema_salvar(&s) ? "Dados salvos. Ate logo!" : "ERRO ao salvar os dados!");
    sistema_liberar(&s);
    return 0;
}
