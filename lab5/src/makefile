CC=gcc
CFLAGS=-I. -pthread

all : mutex mutex_nolock factorial deadlock

mutex : mutex.c
	$(CC) -o mutex mutex.c $(CFLAGS)

mutex_nolock : mutex.c
	$(CC) -DWITHOUT_MUTEX -o mutex_nolock mutex.c $(CFLAGS)

factorial : factorial.c
	$(CC) -o factorial factorial.c $(CFLAGS)

deadlock : deadlock.c
	$(CC) -o deadlock deadlock.c $(CFLAGS)

clean :
	rm -f *.o mutex mutex_nolock factorial deadlock
