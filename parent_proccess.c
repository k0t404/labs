#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int close_fd(int fd)
{
    if (close(fd) < 0) {
        perror("close");
        return -1;
    }
    return 0;
}

static int open_input(void)
{
    char *name = NULL;
    size_t size = 0;
    if (getline(&name, &size, stdin) < 0) {
        if (feof(stdin))
            fprintf(stderr, "Expected a file name\n");
        else
            perror("getline");
        free(name);
        return -1;
    }
    name[strcspn(name, "\r\n")] = '\0';
    int fd = open(name, O_RDONLY);
    if (fd < 0)
        perror(name);
    free(name);
    return fd;
}

static void launch(int input, int channel[2])
{
    if (close_fd(channel[0]) < 0)
        _exit(1);
    if (dup2(input, STDIN_FILENO) < 0 || dup2(channel[1], STDOUT_FILENO) < 0) {
        perror("dup2");
        _exit(1);
    }
    if (close_fd(input) < 0 || close_fd(channel[1]) < 0)
        _exit(1);

    char path[PATH_MAX + sizeof("child_proccess")];
    ssize_t len = readlink("/proc/self/exe", path, PATH_MAX);
    if (len < 0) {
        perror("readlink");
        _exit(1);
    }
    path[len] = '\0';
    char *name = strrchr(path, '/');
    if (len == PATH_MAX || name == NULL) {
        fprintf(stderr, "Cannot determine program directory\n");
        _exit(1);
    }
    strcpy(name + 1, "child_proccess");
    execl(path, "child_proccess", (char *)NULL);
    perror("execl");
    _exit(1);
}

static int copy_results(int fd)
{
    char buffer[4096];
    for (;;) {
        ssize_t n = read(fd, buffer, sizeof(buffer));
        if (n == 0)
            return 0;
        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("read");
            return 1;
        }
        ssize_t sent = 0;
        while (sent < n) {
            ssize_t count = write(STDOUT_FILENO, buffer + sent, n - sent);
            if (count == 0) {
                fprintf(stderr, "No data written to stdout\n");
                return 1;
            }
            if (count < 0) {
                if (errno == EINTR)
                    continue;
                perror("stdout");
                return 1;
            }
            sent += count;
        }
    }
}

int main(void)
{
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return 1;
    }
    int input = open_input();
    if (input < 0)
        return 1;
    int channel[2];
    if (pipe(channel) < 0) {
        perror("pipe");
        close_fd(input);
        return 1;
    }

    pid_t child = fork();
    if (child == 0)
        launch(input, channel);
    if (child < 0) {
        perror("fork");
        close_fd(input);
        close_fd(channel[0]);
        close_fd(channel[1]);
        return 1;
    }

    fprintf(stderr, "Parent PID: %ld, child PID: %ld\n", (long)getpid(), (long)child);
    int error = close_fd(input) < 0;
    if (close_fd(channel[1]) < 0)
        error = 1;
    if (copy_results(channel[0]) != 0)
        error = 1;
    if (close_fd(channel[0]) < 0)
        error = 1;

    int status;
    pid_t result;
    do {
        result = waitpid(child, &status, 0);
    } while (result < 0 && errno == EINTR);

    if (result < 0) {
        perror("waitpid");
        return 1;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Child process failed\n");
        return 1;
    }
    return error;
}
