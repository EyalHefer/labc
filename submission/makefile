CC = gcc
CFLAGS = -Wall -g

all: myshell mypipeline

myshell: myshell.o LineParser.o
	$(CC) $(CFLAGS) -o myshell myshell.o LineParser.o

mypipeline: mypipeline.o
	$(CC) $(CFLAGS) -o mypipeline mypipeline.o

myshell.o: myshell.c LineParser.h
	$(CC) $(CFLAGS) -c myshell.c

LineParser.o: LineParser.c LineParser.h
	$(CC) $(CFLAGS) -c LineParser.c

mypipeline.o: mypipeline.c
	$(CC) $(CFLAGS) -c mypipeline.c

clean:
	rm -f *.o myshell mypipeline
