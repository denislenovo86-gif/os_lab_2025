CC=gcc
CFLAGS=-I.

all : parallel_min_max process_memory zombie parallel_sum psum

parallel_min_max : utils.o find_min_max.o utils.h find_min_max.h
	$(CC) -o parallel_min_max utils.o find_min_max.o parallel_min_max.c $(CFLAGS)

process_memory : process_memory.c
	$(CC) -o process_memory process_memory.c $(CFLAGS)

zombie : zombie.c
	$(CC) -o zombie zombie.c $(CFLAGS)

parallel_sum : utils.o libsum.a parallel_sum.c
	$(CC) -o parallel_sum parallel_sum.c utils.o -L. -lsum -lpthread $(CFLAGS)

psum : utils.o libsum.a parallel_sum.c
	$(CC) -o psum parallel_sum.c utils.o -L. -lsum -lpthread $(CFLAGS)

libsum.a : sum.o
	ar rcs libsum.a sum.o

sum.o : sum.c sum.h
	$(CC) -o sum.o -c sum.c $(CFLAGS)

utils.o : utils.c utils.h
	$(CC) -o utils.o -c utils.c $(CFLAGS)

find_min_max.o : find_min_max.c utils.h find_min_max.h
	$(CC) -o find_min_max.o -c find_min_max.c $(CFLAGS)

clean :
	rm -f *.o *.a parallel_min_max process_memory zombie parallel_sum psum
