CC=gcc
CFLAGS=-std=c11 -Wall -Wextra -Werror -Iinclude
SRC=src/agenda.c src/main.c
EXE=agenda_cli.exe

all: $(EXE)

$(EXE): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(EXE)

run: all
	./$(EXE) list

clean:
	rm -f $(EXE)
