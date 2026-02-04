#ifndef AGENDA_H
#define AGENDA_H

#include <stddef.h>

#define NAME_MAX_LEN   64
#define PHONE_MAX_LEN  24
#define EMAIL_MAX_LEN  80

typedef struct Contact {
    int  id;                      // incremental
    unsigned char active;         // 1 = ativo, 0 = removido (remoção lógica)
    char name[NAME_MAX_LEN];
    char phone[PHONE_MAX_LEN];
    char email[EMAIL_MAX_LEN];
} Contact;

typedef enum {
    AGENDA_OK = 0,
    AGENDA_ERR_IO = 1,
    AGENDA_ERR_NOT_FOUND = 2,
    AGENDA_ERR_INVALID = 3
} AgendaResult;

AgendaResult agenda_add(const char *path, const char *name, const char *phone, const char *email, int *out_id);
AgendaResult agenda_list(const char *path);
AgendaResult agenda_find(const char *path, const char *query);
AgendaResult agenda_remove(const char *path, int id);
AgendaResult agenda_update(const char *path, int id, const char *field, const char *value);

#endif
