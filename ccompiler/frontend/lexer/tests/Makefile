CC = gcc
CFLAGS = -g -Wall -I../../../..
SRC = ../lexer.c ../token.c
LIB = -L../../../../lib -lcore

all = test_all

test_all: test
	./test

run:
	$(CC) $(CFLAGS) $(SRC) run.c $(LIB) -o run

test:
	$(CC) $(CFLAGS) $(SRC) $(LIB) -o test test.c

clean:
	rm -f test run
