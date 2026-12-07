#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>

int main(void) {
    char *filename = NULL;
    size_t filename_size = 0;

    printf("PID родителя: %d\n", (int)getpid());
    printf("Введите имя файла:\n");

    // Ввод имени файла
    ssize_t length = getline(&filename, &filename_size, stdin);

    if (length == -1) {
        fprintf(stderr, "Ошибка ввода имени файла\n");
        free(filename);
        return 1;
    }

    // Удаление переноса строки
    if (filename[length - 1] == '\n') {
        filename[length - 1] = '\0';
        length--;
    }

    // Проверка длины имени файла
    if (length == 0 || length > 255) {
        fprintf(stderr, "Недопустимая длина имени файла\n");
        free(filename);
        return 1;
    }

    // Ввод одной строки чисел
    char *line = NULL;
    size_t line_size = 0;

    printf("Введите числа:\n");

    ssize_t count = getline(&line, &line_size, stdin);

    if (count == -1) {
        fprintf(stderr, "Ошибка ввода чисел\n");
        free(filename);
        free(line);
        return 1;
    }

    // Игнорирование SIGPIPE
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("Ошибка signal");
        free(filename);
        free(line);
        return 1;
    }

    // Создание каналов
		int p1[2], p2[2];

		if (pipe(p1) == -1) {
			perror("Ошибка создания первого канала");
			free(filename);
			free(line);
			return 1;
		}

		if (pipe(p2) == -1) {
			perror("Ошибка создания второго канала");

			close(p1[0]);
			close(p1[1]);

			free(filename);
			free(line);
			return 1;
		}

		// Создание дочернего процесса
		pid_t pid = fork();

		if (pid == -1) {
			perror("Ошибка fork");

			close(p1[0]);
			close(p1[1]);
			close(p2[0]);
			close(p2[1]);

			free(filename);
			free(line);
			return 1;
		}

    // Настройка дочернего процесса
    if (pid == 0) {
        if (close(p1[1]) == -1 || close(p2[0]) == -1 ||
            dup2(p1[0], STDIN_FILENO) == -1 ||
            dup2(p2[1], STDOUT_FILENO) == -1 ||
            close(p1[0]) == -1 || close(p2[1]) == -1) {
            perror("Ошибка настройки каналов");
            _exit(1);
        }

        execl("./child", "child", filename, (char *)NULL);

        perror("Ошибка execl");
        _exit(1);
    }

    free(filename);

    // Закрытие ненужных концов каналов
    int error = 0;

    if (close(p1[0]) == -1) {
        perror("Ошибка close");
        error = 1;
    }

    if (close(p2[1]) == -1) {
        perror("Ошибка close");
        error = 1;
    }

    // Передача строки ребёнку
    ssize_t sent = 0;

    while (error == 0 && sent < count) {
        ssize_t n = write(p1[1], line + sent, count - sent);

        if (n == -1 && errno == EINTR)
            continue;

        if (n <= 0) {
            perror("Ошибка write");
            error = 1;
            break;
        }

        sent += n;
    }

    free(line);

    // Закрытие первого канала
    if (close(p1[1]) == -1) {
        perror("Ошибка close");
        error = 1;
    }

    // Получение ответа ребёнка
    char answer;
    ssize_t n;

    do {
        n = read(p2[0], &answer, 1);
    } while (n == -1 && errno == EINTR);

    if (n == 1) {
        if (answer == '1')
            printf("Ошибка: деление на ноль\n");
    } else {
        if (n == -1)
            perror("Ошибка read");
        else
            fprintf(stderr, "Ребёнок не отправил ответ\n");

        error = 1;
    }

    if (close(p2[0]) == -1) {
        perror("Ошибка close");
        error = 1;
    }

    // Ожидание завершения ребёнка
    int status;
    pid_t finished;

    do {
        finished = waitpid(pid, &status, 0);
    } while (finished == -1 && errno == EINTR);

    if (finished == -1) {
        perror("Ошибка waitpid");
        return 1;
    }

    if (status != 0) {
        fprintf(stderr, "Ошибка дочернего процесса\n");
        return 1;
    }

    return error;
}