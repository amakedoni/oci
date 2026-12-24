# Лабораторная работа № 1

Профиль системных вызовов Info-ZIP при создании архива и добавлении файла в существующий архив.

## Запуск в Docker

Выполните из корня репозитория в терминале macOS.

```sh
docker run --rm -i -v "$PWD/lab01/src:/out" ubuntu:24.04 bash -s <<'BASH'
set -euo pipefail
apt-get update -qq
apt-get install -y --no-install-recommends strace zip unzip
export LC_ALL=C
cd "$(mktemp -d)"

for _ in 1 2 3 4 5 6 7 8; do
    printf '%s\n' 'A file for the strace lab.'
done > input.txt
printf '%s\n' 'A second test file.' > note.txt

{
    strace -f -y -s 256 -o zip-create.log zip sample.zip input.txt
    strace -f -y -s 256 -o zip-update.log zip sample.zip note.txt
    unzip -t sample.zip
    unzip -p sample.zip input.txt | cmp input.txt -
    unzip -p sample.zip note.txt | cmp note.txt -
} > results.txt
cat results.txt
cat zip-create.log zip-update.log > /out/strace.log
BASH
```

После проверки архива оба запуска сохраняются подряд в `lab01/src/strace.log`. Повторный запуск перезаписывает этот журнал.

## Материалы

- [Отчёт](report/report.docx)
- [Трассировка zip](src/strace.log)

## Что показать на защите

1. При создании архива `read` прочитал 216 байт из `input.txt`. Успешный `renameat` дал временному файлу имя `sample.zip`.
2. При обновлении `zip` прочитал старый `sample.zip` и новый `note.txt`. После записи временного архива `unlinkat` удалил старое имя, а `renameat` присвоил его новому файлу.
