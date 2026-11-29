
#include <math.h>
#include <stdlib.h>

float Derivative(float A, float deltaX)
{
    return (cosf(A + deltaX) - cosf(A)) / deltaX;
}

char *translation(long x)
{
    // Считаем количество цифр.
    long n = x;
    int length = 1;

    while (n / 2 != 0) {
        n /= 2;
        length++;
    }

    int start = 0;

    if (x < 0) {
        length++;
        start = 1;
    }

    char *result = malloc(length + 1);

    if (result == NULL)
        return NULL;

    // Записываем цифры справа налево.
    result[length] = '\0';

    if (start == 1)
        result[0] = '-';

    for (int i = length - 1; i >= start; i--) {
        int digit = x % 2;

        if (digit < 0)
            digit = -digit;

        result[i] = '0' + digit;
        x /= 2;
    }

    return result;
}
