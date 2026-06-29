CC = gcc
TARGETS = server client
CFLAGS = -Wall -Wextra -O2

.PHONY : all clean

all : $(TARGETS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

server: server.o
	$(CC) server.o -o server

client: client.o
	$(CC) client.o -o client


clean:
	rm -f *.o $(TARGETS)
