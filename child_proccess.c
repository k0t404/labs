#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *line = NULL;
    size_t size = 0;
    int error = 0;

    while (getline(&line, &size, stdin) != -1) {
        long long sum = 0;
        char *p = line;
        char *end;
        for (;;) {
            int value = (int)strtol(p, &end, 10);
            if (end == p)
                break;
            sum += value;
            p = end;
        }
        if (p == line)
            continue;
        if (printf("%lld\n", sum) < 0) {
            perror("printf");
            error = 1;
            break;
        }
    }
    if (!error && !feof(stdin)) {
        perror("getline");
        error = 1;
    }
    free(line);
    if (fflush(stdout) == EOF) {
        perror("fflush");
        error = 1;
    }
    return error;
}
