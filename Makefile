CC = gcc
CFLAGS = -Wall -g

all: copy_my

copy_my: my_copy.c
	$(CC) $(CFLAGS) -o copy_my my_copy.c

clean:
	rm -f copy_my