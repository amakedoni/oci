#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <errno.h>

int main(void) {
    char *filename = NULL, *line = NULL;
    size_t filename_size = 0, line_size = 0;
    int error = 1;
    pid_t pid = -1;

    // Ввод имени файла
    printf("PID родителя: %d\nВведите имя файла:\n", (int)getpid());

    ssize_t length = getline(&filename, &filename_size, stdin);

    if (length == -1) {
        fprintf(stderr, "Ошибка ввода имени файла\n");
        goto cleanup;
    }

    if (filename[length - 1] == '\n') {
        filename[length - 1] = '\0';
        length--;
    }

    if (length == 0 || length > 255) {
        fprintf(stderr, "Недопустимая длина имени файла\n");
        goto cleanup;
    }

    // Ввод строки чисел
    printf("Введите числа:\n");
    ssize_t count = getline(&line, &line_size, stdin);

    if (count == -1) {
        fprintf(stderr, "Ошибка ввода чисел\n");
        goto cleanup;
    }

    // Создание временного файла
    FILE *temp = tmpfile();

    if (temp == NULL) {
        perror("Ошибка tmpfile");
        goto cleanup;
    }

    int fd = fileno(temp);

    if (fd == -1) {
        perror("Ошибка fileno");
        goto close_temp;
    }

    // Установка размера файла
    size_t size = (size_t)count;

    if (ftruncate(fd, count) == -1) {
        perror("Ошибка ftruncate");
        goto close_temp;
    }

    // Отображение файла в память
    char *memory = mmap(NULL, size,
        PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    if (memory == MAP_FAILED) {
        perror("Ошибка mmap");
        goto close_temp;
    }

    memcpy(memory, line, size);

    if (fflush(stdout) == EOF) {
        perror("Ошибка fflush");
        goto unmap;
    }

    // Создание дочернего процесса
    pid = fork();

    if (pid == -1) {
        perror("Ошибка fork");
        goto unmap;
    }

    if (pid == 0) {
        fprintf(stderr, "PID ребёнка: %d\n", (int)getpid());

        FILE *input = fmemopen(memory, size, "r");

        if (input == NULL) {
            perror("Ошибка fmemopen");
            goto unmap;
        }

        // Последовательное деление
        float result, number;
        char answer = '0';
        int scanned;

        if (fscanf(input, "%f", &result) != 1) {
            fprintf(stderr, "Ошибка ввода чисел\n");
        } else {
            while ((scanned = fscanf(input, "%f", &number)) == 1) {
                if (number == 0)
                    answer = '1';

                if (answer == '0')
                    result = result / number;
            }

            if (scanned != EOF || ferror(input) != 0) {
                fprintf(stderr, "Ошибка чтения чисел\n");
            } else {
                FILE *file = fopen(filename, "w");

                if (file == NULL) {
                    perror("Ошибка fopen");
                } else {
                    error = 0;

                    if (answer == '0' && fprintf(file, "%g\n", result) < 0) {
                        perror("Ошибка записи");
                        error = 1;
                    }

                    if (fclose(file) == EOF) {
                        perror("Ошибка fclose");
                        error = 1;
                    }
                }
            }
        }

        if (fclose(input) == EOF) {
            perror("Ошибка fclose");
            error = 1;
        }

        // Передача ответа родителю
        memory[0] = answer;

    } else {
        // Ожидание завершения ребёнка
        int status;
        pid_t finished;

        do {
            finished = waitpid(pid, &status, 0);
        } while (finished == -1 && errno == EINTR);

        if (finished == -1) {
            perror("Ошибка waitpid");
        } else if (status != 0) {
            fprintf(stderr, "Ошибка дочернего процесса\n");
        } else {
            if (memory[0] == '1')
                printf("Ошибка: деление на ноль\n");

            error = 0;
        }
    }

unmap:
    if (munmap(memory, size) == -1) {
        perror("Ошибка munmap");
        error = 1;
    }

close_temp:
    if (fclose(temp) == EOF) {
        perror("Ошибка fclose");
        error = 1;
    }

cleanup:
    free(filename);
    free(line);

    if (pid == 0)
        _exit(error);

    return error;
}