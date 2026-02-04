#include "agenda.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>

static void safe_copy(char *dst, size_t dst_size, const char *src) {
    if (!dst || dst_size == 0) return;
    if (!src) src = "";
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
}

static int contains_substring_case_insensitive(const char *haystack, const char *needle) {
    if (!haystack || !needle) return 0;
    if (*needle == '\0') return 1;

    size_t nlen = strlen(needle);
    for (const char *p = haystack; *p; p++) {
        size_t i = 0;
        while (i < nlen && p[i] && (unsigned char)tolower((unsigned char)p[i]) == (unsigned char)tolower((unsigned char)needle[i])) {
            i++;
        }
        if (i == nlen) return 1;
    }
    return 0;
}

static int file_exists_and_open(const char *path, FILE **out) {
    *out = fopen(path, "rb+");          // leitura + escrita
    if (*out) return 1;
    *out = fopen(path, "wb+");          // cria se não existir
    return *out != NULL;
}

static int get_next_id(FILE *f) {
    // regra simples: varrer tudo e pegar max(id) + 1 (id sempre cresce)
    Contact c;
    int max_id = 0;

    rewind(f);
    while (fread(&c, sizeof(Contact), 1, f) == 1) {
        if (c.id > max_id) max_id = c.id;
    }
    return max_id + 1;
}

static long find_contact_offset_by_id(FILE *f, int id, Contact *out_contact) {
    Contact c;
    long offset = 0;

    rewind(f);
    while (fread(&c, sizeof(Contact), 1, f) == 1) {
        if (c.id == id) {
            if (out_contact) *out_contact = c;
            // offset do início desse registro
            return offset;
        }
        offset += (long)sizeof(Contact);
    }
    return -1;
}

static void print_contact(const Contact *c) {
    printf("ID: %d | %s\n", c->id, c->active ? "ATIVO" : "REMOVIDO");
    printf("  Nome: %s\n", c->name);
    printf("  Tel:  %s\n", c->phone);
    printf("  Mail: %s\n", c->email);
}

AgendaResult agenda_add(const char *path, const char *name, const char *phone, const char *email, int *out_id) {
    if (!path || !name || !phone || !email) return AGENDA_ERR_INVALID;

    FILE *f = NULL;
    if (!file_exists_and_open(path, &f)) return AGENDA_ERR_IO;

    int new_id = get_next_id(f);

    Contact c;
    c.id = new_id;
    c.active = 1;
    safe_copy(c.name,  sizeof(c.name),  name);
    safe_copy(c.phone, sizeof(c.phone), phone);
    safe_copy(c.email, sizeof(c.email), email);

    // append no final
    fseek(f, 0, SEEK_END);
    if (fwrite(&c, sizeof(Contact), 1, f) != 1) {
        fclose(f);
        return AGENDA_ERR_IO;
    }

    fclose(f);
    if (out_id) *out_id = new_id;
    return AGENDA_OK;
}

AgendaResult agenda_list(const char *path) {
    if (!path) return AGENDA_ERR_INVALID;

    FILE *f = fopen(path, "rb");
    if (!f) {
        printf("Nenhum arquivo encontrado ainda (%s). Use add para criar.\n", path);
        return AGENDA_OK;
    }

    Contact c;
    int count = 0;

    while (fread(&c, sizeof(Contact), 1, f) == 1) {
        if (c.active) {
            print_contact(&c);
            count++;
        }
    }

    fclose(f);
    if (count == 0) printf("Nenhum contato ativo.\n");
    return AGENDA_OK;
}

AgendaResult agenda_find(const char *path, const char *query) {
    if (!path || !query) return AGENDA_ERR_INVALID;

    FILE *f = fopen(path, "rb");
    if (!f) return AGENDA_ERR_IO;

    Contact c;
    int count = 0;

    while (fread(&c, sizeof(Contact), 1, f) == 1) {
        if (!c.active) continue;

        if (contains_substring_case_insensitive(c.name, query) ||
            contains_substring_case_insensitive(c.phone, query) ||
            contains_substring_case_insensitive(c.email, query)) {
            print_contact(&c);
            count++;
        }
    }

    fclose(f);
    if (count == 0) printf("Nenhum contato encontrado para: \"%s\"\n", query);
    return AGENDA_OK;
}

AgendaResult agenda_remove(const char *path, int id) {
    if (!path || id <= 0) return AGENDA_ERR_INVALID;

    FILE *f = NULL;
    if (!file_exists_and_open(path, &f)) return AGENDA_ERR_IO;

    Contact c;
    long off = find_contact_offset_by_id(f, id, &c);
    if (off < 0) {
        fclose(f);
        return AGENDA_ERR_NOT_FOUND;
    }

    if (!c.active) {
        fclose(f);
        return AGENDA_OK; // já removido
    }

    c.active = 0;

    // volta no registro e sobrescreve
    fseek(f, off, SEEK_SET);
    if (fwrite(&c, sizeof(Contact), 1, f) != 1) {
        fclose(f);
        return AGENDA_ERR_IO;
    }

    fclose(f);
    return AGENDA_OK;
}

AgendaResult agenda_update(const char *path, int id, const char *field, const char *value) {
    if (!path || id <= 0 || !field || !value) return AGENDA_ERR_INVALID;

    FILE *f = NULL;
    if (!file_exists_and_open(path, &f)) return AGENDA_ERR_IO;

    Contact c;
    long off = find_contact_offset_by_id(f, id, &c);
    if (off < 0) {
        fclose(f);
        return AGENDA_ERR_NOT_FOUND;
    }

    if (!c.active) {
        fclose(f);
        return AGENDA_ERR_INVALID; // não atualiza removido (decisão de projeto)
    }

    if (strcmp(field, "name") == 0) {
        safe_copy(c.name, sizeof(c.name), value);
    } else if (strcmp(field, "phone") == 0) {
        safe_copy(c.phone, sizeof(c.phone), value);
    } else if (strcmp(field, "email") == 0) {
        safe_copy(c.email, sizeof(c.email), value);
    } else {
        fclose(f);
        return AGENDA_ERR_INVALID;
    }

    fseek(f, off, SEEK_SET);
    if (fwrite(&c, sizeof(Contact), 1, f) != 1) {
        fclose(f);
        return AGENDA_ERR_IO;
    }

    fclose(f);
    return AGENDA_OK;
}
