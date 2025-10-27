# Nome del compilatore
CC = gcc

# Opzioni di compilazione
CFLAGS = -Wall

# File sorgente
SRCS = utility.c

# File oggetto per utility
OBJS = utility.o

# Obiettivi principali
all: client server

# Regola per il client
client: client.o utility.o
	$(CC) $(CFLAGS) -o client client.o utility.o

# Regola per il server
server: server.o utility.o
	$(CC) $(CFLAGS) -o server server.o utility.o

# Regola per compilare client.o
client.o: client.c utility.h
	$(CC) $(CFLAGS) -c client.c

# Regola per compilare server.o
server.o: server.c utility.h
	$(CC) $(CFLAGS) -c server.c

# Regola per compilare utility.o
utility.o: utility.c utility.h
	$(CC) $(CFLAGS) -c utility.c

# Pulizia dei file oggetto ed eseguibili
clean:
	rm -f *.o client server





