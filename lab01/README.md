# Лабораторная работа № 1

Профиль системных вызовов `cat` при выводе содержимого одного и двух файлов.

## Запуск в Docker

Выполните из корня репозитория в терминале macOS.

```sh
docker run --rm -i -v "$PWD/lab01/src:/out" ubuntu:24.04 bash -s <<'BASH'
set -euo pipefail
apt-get update -qq
apt-get install -y --no-install-recommends strace
export LC_ALL=C
cd "$(mktemp -d)"

printf 'First line\n' > first.txt
printf 'Second line\n' > second.txt

printf '%s\n' 'cat first.txt'
strace -y -o cat-one.log cat first.txt
printf '\n%s\n' 'cat first.txt second.txt'
strace -y -o cat-two.log cat first.txt second.txt

cat cat-one.log cat-two.log > /out/strace.log
BASH
```

Оба запуска сохраняются подряд в `lab01/src/strace.log`. Повторный запуск перезаписывает этот журнал.

## Материалы

- [Отчёт](report/report.docx)
- [Трассировка cat](src/strace.log)

## Что показать на защите

1. При `cat first.txt` вызов `openat` открывает файл, `read` читает его содержимое, а `write(1, ...)` передаёт данные в стандартный вывод.
2. При `cat first.txt second.txt` те же вызовы выполняются для второго файла. Строки выводятся в порядке указания файлов.
