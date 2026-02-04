#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "agenda.h"

static void print_help(void) {
    printf(
        "agenda_cli (arquivo: agenda.dat)\n\n"
        "Comandos:\n"
        "  add \"Nome\" \"Telefone\" \"Email\"\n"
        "  list\n"
        "  find \"texto\"\n"
        "  remove ID\n"
        "  update ID field value\n"
        "    field: name | phone | email\n\n"
        "Exemplos:\n"
        "  ./agenda_cli.exe add \"Joao\" \"11999990000\" \"joao@email.com\"\n"
        "  ./agenda_cli.exe list\n"
        "  ./agenda_cli.exe find \"joao\"\n"
        "  ./agenda_cli.exe remove 1\n"
        "  ./agenda_cli.exe update 2 phone \"11888887777\"\n"
    );
}

int main(int argc, char **argv) {
    const char *db_path = "agenda.dat";

    if (argc < 2) {
        print_help();
        return 1;
    }

    const char *cmd = argv[1];

    if (strcmp(cmd, "add") == 0) {
        if (argc != 5) {
            printf("Uso: add \"Nome\" \"Telefone\" \"Email\"\n");
            return 1;
        }
        int id = 0;
        AgendaResult r = agenda_add(db_path, argv[2], argv[3], argv[4], &id);
        if (r == AGENDA_OK) {
            printf("Contato criado com ID %d.\n", id);
            return 0;
        }
        printf("Erro ao adicionar (code=%d).\n", r);
        return 1;
    }

    if (strcmp(cmd, "list") == 0) {
        AgendaResult r = agenda_list(db_path);
        return (r == AGENDA_OK) ? 0 : 1;
    }

    if (strcmp(cmd, "find") == 0) {
        if (argc != 3) {
            printf("Uso: find \"texto\"\n");
            return 1;
        }
        AgendaResult r = agenda_find(db_path, argv[2]);
        return (r == AGENDA_OK) ? 0 : 1;
    }

    if (strcmp(cmd, "remove") == 0) {
        if (argc != 3) {
            printf("Uso: remove ID\n");
            return 1;
        }
        int id = atoi(argv[2]);
        AgendaResult r = agenda_remove(db_path, id);
        if (r == AGENDA_OK) {
            printf("Contato %d removido (remoção lógica).\n", id);
            return 0;
        }
        if (r == AGENDA_ERR_NOT_FOUND) {
            printf("ID %d não encontrado.\n", id);
            return 1;
        }
        printf("Erro ao remover (code=%d).\n", r);
        return 1;
    }

    if (strcmp(cmd, "update") == 0) {
        if (argc != 5) {
            printf("Uso: update ID field value\n");
            return 1;
        }
        int id = atoi(argv[2]);
        const char *field = argv[3];
        const char *value = argv[4];

        AgendaResult r = agenda_update(db_path, id, field, value);
        if (r == AGENDA_OK) {
            printf("Contato %d atualizado (%s).\n", id, field);
            return 0;
        }
        if (r == AGENDA_ERR_NOT_FOUND) {
            printf("ID %d não encontrado.\n", id);
            return 1;
        }
        printf("Erro ao atualizar (field inválido ou contato removido) (code=%d).\n", r);
        return 1;
    }

    print_help();
    return 1;
}
