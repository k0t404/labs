#include <stdio.h>

#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>


static char CHILD_PROGRAMM_NAME[] = "child_proccess";




int main(int argc, char** argv) {
    char progpath[1024];
	{
		// NOTE: Read full program path, including its name
		ssize_t len = readlink("/proc/self/exe", progpath,
		                       sizeof(progpath) - 1);
		if (len == -1) {
			const char msg[] = "error: failed to read full program path\n";
			write(STDERR_FILENO, msg, sizeof(msg));
			exit(EXIT_FAILURE);
		}

		// NOTE: Trim the path to first slash from the end
		while (progpath[len] != '/')
			--len;

		progpath[len] = '\0';
	}

    int child_parent[2];
    if (pipe(child_parent) == -1) {
        exit(EXIT_FAILURE);
    }

    const pid_t child = fork();

    pid_t pid = getpid();

    switch (child) {
        case -1: {
            exit(EXIT_FAILURE);
        } break;

        case 0: {
            int32_t file = open(argv[1], O_RDONLY);
            if (file == -1) {
                exit(EXIT_FAILURE);
            }

            close(child_parent[0]);

            dup2(file, STDIN_FILENO);
            close(file);

            dup2(child_parent[1], STDOUT_FILENO);
            close(child_parent[1]);

            char path[1024];
			snprintf(path, sizeof(path) - 1, "%s/%s", progpath, CHILD_PROGRAMM_NAME);

            char* const args[] = {CHILD_PROGRAMM_NAME, NULL};

            int32_t status = execv(path, args);
            if (status == -1) {
                exit(EXIT_FAILURE);
            }

        } break;

        default: {
            close(child_parent[1]);

            char buff[4096];
            ssize_t bytes;

            while (bytes = read(child_parent[0], buff, sizeof(buff))) {
             if (bytes < 0) {
                    exit(EXIT_FAILURE);
                } else if (buff[0] == '\n') {
                    break;
                }

                write(STDOUT_FILENO, buff, bytes);

            }

            close(child_parent[0]);

            wait(NULL);
        } break;
    }
    return 0;
}
