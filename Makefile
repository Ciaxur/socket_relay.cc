CC = g++
FLAGS = -O3 -ggdb -std=c++20 -lfmt -Wall -Werror
INCLUDES = -I. -I./src

run: app
	./app

app: main.o socket.o client_socket.o relay_tcp_server.o
	$(CC) $(FLAGS) $(INCLUDES) $^ -o app

main.o: ./src/main.cc
	$(CC) $(FLAGS) $(INCLUDES) ./src/main.cc -c

socket.o: ./src/socket/socket.h ./src/socket/socket.cc
	$(CC) $(FLAGS) $(INCLUDES) ./src/socket/socket.cc -c

client_socket.o: ./src/socket/client_socket.cc
	$(CC) $(FLAGS) $(INCLUDES) ./src/socket/client_socket.cc -c

relay_tcp_server.o: ./src/socket/relay_tcp_server.cc
	$(CC) $(FLAGS) $(INCLUDES) ./src/socket/relay_tcp_server.cc -c


