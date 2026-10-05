// #include <stdio.h>

#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>


int long_to_string(char *buf, int buf_size, long int num) {
    if (buf_size < 2) return 0;

    char temp[64];
    int pos = 0;
    int is_negative = 0;

    if (num < 0) {
        is_negative = 1;
        num = -num;
    }


    if (num == 0) {
        temp[pos++] = '0';
    } else {
        while (num > 0) {
            temp[pos++] = '0' + (num % 10);
            num /= 10;
        }
    }


    int buf_pos = 0;

    if (is_negative && buf_pos < buf_size - 1) {
        buf[buf_pos++] = '-';
    }


    for (int i = pos - 1; i >= 0 && buf_pos < buf_size - 1; i--) {
        buf[buf_pos++] = temp[i];
    }


    if (buf_pos < buf_size - 1) {
        buf[buf_pos++] = '\n';
    }

    buf[buf_pos] = '\0';

    return buf_pos; // Возвращаем длину строки
}

int main() {
    long int total_res = 0;
    long int line_res = 0;

    char buff[4096];
    ssize_t bytes;

    while (bytes = read(STDIN_FILENO, buff, sizeof(buff) - 1)) {
        buff[bytes] = '\0';

        if (bytes < 0) {
            exit(EXIT_FAILURE);
        } else if (buff[0] == '\n') {
            break;
        }


        char * lines = strtok(buff, "\n");
        while (lines) {
            char temp[sizeof(char) *strcspn(lines, "\0")];
            strcpy(temp, lines);

            line_res = 0;


            char *current = lines;
            char *endptr;
            while (*current != '\0') {
                long num = strtol(current, &endptr, 10);
                if (endptr == current) {
                    current++;
                } else {
                    line_res += num;
                    current = endptr;
                }
            }
            total_res += line_res;


            char outbuf[64];
            int len = long_to_string(outbuf, sizeof(outbuf), line_res);
            write(STDOUT_FILENO, outbuf, len);

            lines = strtok(NULL, "\n");
        }
    }
    char total_outbuf[64];
    int total_len = long_to_string(total_outbuf, sizeof(total_outbuf), total_res);
    write(STDOUT_FILENO, total_outbuf, total_len);

    return 0;
}
