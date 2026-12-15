# Pruefstand fuer Sandfall
all: test
test: test.c ../Sandfall/slogic.h types.h
	gcc -O2 -Wall -Wextra -o test test.c
	./test
clean:
	rm -f test
