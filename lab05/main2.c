
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <dlfcn.h>

int main(void)
{
    int library = 1;
    int status = 0;
    int command;

    // При каждом переключении загружаем нужную библиотеку.
    while (1) {
        const char *path = "./lib1.so";

        if (library == 2)
            path = "./lib2.so";

        void *handle = dlopen(path, RTLD_NOW);

        if (handle == NULL) {
            fprintf(stderr, "%s\n", dlerror());
            return 1;
        }

        // Получаем адреса функций.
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

        // Выполняем команды до переключения или конца ввода.
        int input = EOF;

        while (status == 0) {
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

        // Закрываем библиотеку перед выходом или переключением.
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
