CC = g++
FLAGS = -O3 -ggdb -std=c++20 -lfmt -Wall -Werror
INCLUDES = -I.

run: app
	./app

app: main.o
	$(CC) $(FLAGS) $(INCLUDES) $^ -o app

main.o: ./src/main.cc
	$(CC) $(FLAGS) $(INCLUDES) ./src/main.cc -c

