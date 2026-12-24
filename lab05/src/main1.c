
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>

float Derivative(float A, float deltaX);
char *translation(long x);

int main(void)
{
    const int interactive = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
    int command;

    if (interactive) {
        printf("Введите команду и аргументы через пробел.\n"
               "  1 A deltaX — производная cos(x) в точке A с шагом deltaX (пример 1 1 0.1)\n"
               "  2 X — перевод целого X из десятичной системы в двоичную (пример 2 10)\n"
               "  Ctrl+D — выход\n");
    }

    while (1) {
        if (interactive) {
            printf("> ");
            fflush(stdout);
        }

        if (scanf("%d", &command) != 1)
            break;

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
