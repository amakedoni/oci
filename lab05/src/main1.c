
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

float Derivative(float A, float deltaX);
char *translation(long x);

int main(void)
{
    int command;

    while (scanf("%d", &command) == 1) {

        if (command == 1) {
            float A, deltaX;

            if (scanf("%f %f", &A, &deltaX) != 2)
                return 1;

            if (deltaX == 0 || isfinite(A) == 0 || isfinite(deltaX) == 0) {
                fprintf(stderr, "Некорректные аргументы\n");
                continue;
            }

            printf("%g\n", Derivative(A, deltaX));

        } else if (command == 2) {
            long x;

            if (scanf("%ld", &x) != 1)
                return 1;

            char *result = translation(x);

            if (result == NULL) {
                fprintf(stderr, "Ошибка памяти\n");
                return 1;
            }

            printf("%s\n", result);
            free(result);

        } else {
            fprintf(stderr, "Неизвестная команда\n");
        }
    }

    return feof(stdin) == 0;
}
