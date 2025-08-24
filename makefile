CC = gcc

server.exe : server.c
	$(CC) server.c -o server.exe
	
client.exe : client.c
	$(CC) client.c -o client.exe