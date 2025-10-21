CC = gcc
CFLAGS = -Wall -Werror -std=gnu99
CLIENT = dbclient
SERVER = dbserver

all: $(CLIENT) $(SERVER)

$(CLIENT): dbclient.c
	$(CC) $(CFLAGS) -o $(CLIENT) dbclient.c

$(SERVER): dbserver.c
	$(CC) $(CFLAGS) -o $(SERVER) dbserver.c -pthread

clean:
	rm -f $(CLIENT) $(SERVER)
