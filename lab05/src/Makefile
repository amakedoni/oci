
all: lib1.so lib2.so program1 program2

lib1.so: lib1.c
	gcc -Wall -fPIC -shared lib1.c -o lib1.so -lm

lib2.so: lib2.c
	gcc -Wall -fPIC -shared lib2.c -o lib2.so -lm

program1: main1.c lib1.so
	gcc -Wall main1.c ./lib1.so -o program1

program2: main2.c
	gcc -Wall main2.c -o program2 -ldl

clean:
	rm -f lib1.so lib2.so program1 program2

.PHONY: all clean
