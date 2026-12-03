CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic

trabalho: Trabalho_Algoritmos_II.c indices_memoria.h compressao_rle.h experimentos.h
	$(CC) $(CFLAGS) Trabalho_Algoritmos_II.c -o trabalho

experimentos: trabalho
	./trabalho --experimentos

testar:
	$(CC) $(CFLAGS) testes/testes.c -o testes_exec
	./testes_exec

clean:
	rm -f trabalho trabalho.exe testes_exec testes_exec.exe

.PHONY: experimentos testar clean
