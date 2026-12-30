CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -g

preprocessor: preprocessor.c
	$(CC) $(CFLAGS) preprocessor.c -o preprocessor

test: preprocessor
	sh test.sh

clean:
	rm -f preprocessor *.i

.PHONY: test clean
