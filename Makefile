CC=gcc
CFLAGS=-Wall -g

all: mem_sim

mem_sim: memory_manager.c
	$(CC) $(CFLAGS) memory_manager.c -o mem_sim

clean:
	rm -f mem_sim
