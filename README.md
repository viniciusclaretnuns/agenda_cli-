# agenda_cli (C)

CRUD simples de contatos com persistência em arquivo binário (`agenda.dat`).
- Remoção lógica (campo `active`)
- Update in-place com `fseek/fread/fwrite`

## Build (MSYS2)
```bash
mingw32-make
