int main(void) {
    int unused = 42;
    return 0;
}

gcc -std=gnu11 demo.c -o demo
gcc -std=gnu11 -Wall demo.c -o demo