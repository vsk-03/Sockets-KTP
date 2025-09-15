CC = gcc
CFLAGS = -Wall

all: libksocket.a initksocket user1 user2
	./initksocket

libksocket.a: ksocket.o
	ar rcs libksocket.a ksocket.o

initksocket: initksocket.o ksocket.h 
	$(CC) $(CFLAGS) -o initksocket initksocket.o -lpthread -lksocket -L.

user1: user1.c libksocket.a
	$(CC) $(CFLAGS) -o user1 user1.c -L. -lksocket -lpthread

user2: user2.c libksocket.a
	$(CC) $(CFLAGS) -o user2 user2.c -L. -lksocket -lpthread

ksocket.o: ksocket.c ksocket.h
	$(CC) $(CFLAGS) -c ksocket.c

initksocket.o: initksocket.c
	$(CC) $(CFLAGS) -c initksocket.c

clean:
	rm -f *.o *.a *.gch initksocket user1 user2