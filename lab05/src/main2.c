
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <dlfcn.h>
#include <unistd.h>

int main(void)
{
    const int interactive = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
    int library = 1;
    int status = 0;
    int command;

    if (interactive) {
        printf("Сейчас выбрана библиотека %d. Введите команду и аргументы через пробел.\n"
               "  0 — переключить библиотеку\n"
               "  1 A deltaX — производная cos(x) в точке A с шагом deltaX (пример 1 1 0.1)\n"
               "  2 X — перевод целого X из десятичной системы (пример 2 10)\n"
               "        Библиотека 1 переводит в двоичную, библиотека 2 — в троичную.\n"
               "  Ctrl+D — выход\n",
               library);
    }

    while (1) {
        const char *path = "./lib1.so";

        if (library == 2)
            path = "./lib2.so";

        void *handle = dlopen(path, RTLD_NOW);

        if (handle == NULL) {
            fprintf(stderr, "%s\n", dlerror());
            return 1;
        }

        dlerror();

        float (*Derivative)(float, float) =
            dlsym(handle, "Derivative");

        const char *error = dlerror();

        if (error != NULL) {
            fprintf(stderr, "%s\n", error);
            status = 1;
        }

        char *(*translation)(long) =
            dlsym(handle, "translation");

        error = dlerror();

        if (error != NULL) {
            fprintf(stderr, "%s\n", error);
            status = 1;
        }

        int input = EOF;

        while (status == 0) {
            if (interactive) {
                printf("> ");
                fflush(stdout);
            }

            input = scanf("%d", &command);

            if (input != 1 || command == 0)
                break;

            if (command == 1) {
                float A, deltaX;

                if (scanf("%f %f", &A, &deltaX) != 2) {
                    fprintf(stderr, "Ошибка ввода\n");
                    status = 1;
                    break;
                }

                if (isfinite(A) == 0 || isfinite(deltaX) == 0 || deltaX == 0) {
                    fprintf(stderr, "Некорректные аргументы\n");
                    continue;
                }

                printf("%g\n", Derivative(A, deltaX));

            } else if (command == 2) {
                long x;

                if (scanf("%ld", &x) != 1) {
                    fprintf(stderr, "Ошибка ввода\n");
                    status = 1;
                    break;
                }

                char *result = translation(x);

                if (result == NULL) {
                    fprintf(stderr, "Ошибка выделения памяти\n");
                    status = 1;
                    break;
                }

                printf("%s\n", result);
                free(result);

            } else {
                fprintf(stderr, "Неизвестная команда\n");
            }
        }

        if (dlclose(handle) != 0) {
            fprintf(stderr, "%s\n", dlerror());
            return 1;
        }

        if (status != 0)
            return 1;

        if (input != 1) {
            if (feof(stdin) != 0)
                return 0;

            fprintf(stderr, "Ошибка ввода\n");
            return 1;
        }

        if (library == 1)
            library = 2;
        else
            library = 1;

        printf("Библиотека %d\n", library);
    }
}
