#include <stdio.h>
#include <unistd.h>
#include <errno.h>

int main(int argc, char *argv[]) {
    // Проверка аргументов
    if (argc != 2) {
        fprintf(stderr, "Не указано имя файла\n");
        return 1;
    }

    fprintf(stderr, "PID ребёнка: %d\n", (int)getpid());

    // Чтение первого числа
    float result, number;

    if (fscanf(stdin, "%f", &result) != 1) {
        fprintf(stderr, "Ошибка ввода чисел\n");
        return 1;
    }

    // Последовательное деление
    char answer = '0';
    int scanned;

    while ((scanned = fscanf(stdin, "%f", &number)) == 1) {
        if (number == 0)
            answer = '1';

        if (answer == '0')
            result = result / number;
    }

    // Проверка ошибок чтения
    if (scanned != EOF || ferror(stdin) != 0) {
        fprintf(stderr, "Ошибка чтения чисел\n");
        return 1;
    }

    // Открытие выходного файла
    FILE *file = fopen(argv[1], "w");

    if (file == NULL) {
        perror("Ошибка fopen");
        return 1;
    }

    // Запись результата
    int error = 0;

    if (answer == '0' && fprintf(file, "%g\n", result) < 0) {
        perror("Ошибка записи");
        error = 1;
    }

    if (fclose(file) == EOF) {
        perror("Ошибка fclose");
        error = 1;
    }

    if (error != 0)
        return 1;

    // Отправка ответа родителю
    ssize_t n;

    do {
        n = write(STDOUT_FILENO, &answer, 1);
    } while (n == -1 && errno == EINTR);

    if (n != 1) {
        perror("Ошибка write");
        return 1;
    }

    return 0;
}