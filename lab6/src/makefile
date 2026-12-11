CC=gcc
CFLAGS=-I. -pthread

all : client server

client : client.c libmodulo.a
	$(CC) -o client client.c -L. -lmodulo $(CFLAGS)

server : server.c libmodulo.a
	$(CC) -o server server.c -L. -lmodulo $(CFLAGS)

libmodulo.a : modulo.o
	ar rcs libmodulo.a modulo.o

modulo.o : modulo.c modulo.h
	$(CC) -o modulo.o -c modulo.c $(CFLAGS)

clean :
	rm -f *.o *.a client server
