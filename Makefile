all: myps

myps: myps.c
	gcc -Wall -Wextra myps.c -o myps

clean:
	rm -f myps
