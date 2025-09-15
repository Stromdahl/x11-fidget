CFLAGS=-Wall -Wextra -std=c11 -pedantic -ggdb -O0 -fno-strict-aliasing
LIBS=-lX11

x11fidget: main.c
	$(CC) $(CFLAGS) -o x11fidget main.c $(LIBS)

