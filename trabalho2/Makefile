CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic

trabalho: Trabalho_Algoritmos_II.c indices_memoria.h compressao_rle.h experimentos.h
	$(CC) $(CFLAGS) Trabalho_Algoritmos_II.c -o trabalho

experimentos: trabalho
	./trabalho --experimentos

clean:
	rm -f trabalho trabalho.exe

.PHONY: experimentos clean
