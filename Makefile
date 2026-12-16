all: myps

myps: myps.c
	gcc -Wall -Wextra myps.c -o myps

test: myps
	./myps --version | grep -q "myps 1.0.0"
	./myps -v | grep -q "myps 1.0.0"
	@echo "Version test passed!"


clean:
	rm -f myps
