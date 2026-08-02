#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/ioctl.h>

static struct termios orig_termios;

void restore_terminal(void) {
    tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
}

int main() {
    char line[256];
    char cwd[1024];
    char history[256] = "";
    char c;
    int len = 0;

    char histBuf[5][256];
    int histCount = 0;
    int histIndex = 0;
    memset(histBuf, 0, sizeof(histBuf));

    struct termios raw;
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(restore_terminal);
    raw = orig_termios;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN]  = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);

    printf("Welcome to CG-Shell\n");

    while (1) {
        getcwd(cwd, sizeof(cwd));
        const char *home = getenv("HOME");
        char *dir;
        if (home && strcmp(cwd, home) == 0) {
            dir = "~";
        } else {
            dir = strrchr(cwd, '/');
            dir = dir ? dir + 1 : cwd;
        }

        printf("osc:%s> ", dir);
        fflush(stdout);

        len = 0;
        while (1) {
            read(STDIN_FILENO, &c, 1);

            if (c == '\n') {
                line[len] = '\0';
                putchar('\n');
                break;
            } else if (c == '\b' || c == 127) {
                if (len > 0) {
                    len--;
                    printf("\b \b");
                    fflush(stdout);
                }
            } else if (c == '\033') {
                char seq[2];
                read(STDIN_FILENO, &seq[0], 1);
                read(STDIN_FILENO, &seq[1], 1);

                if (seq[0] == '[') {
                    if (seq[1] == 'A') {
                        if (histIndex > 0 && histCount > 0) {
                            histIndex--;
                            for (int i = 0; i < len; i++) printf("\b \b");
                            strncpy(line, histBuf[histIndex % 5], 255);
                            len = strlen(line);
                            printf("%s", line);
                            fflush(stdout);
                        }
                    } else if (seq[1] == 'B') {
                        if (histIndex < histCount) {
                            histIndex++;
                            for (int i = 0; i < len; i++) printf("\b \b");
                            if (histIndex == histCount) {
                                line[0] = '\0';
                                len = 0;
                            } else {
                                strncpy(line, histBuf[histIndex % 5], 255);
                                len = strlen(line);
                                printf("%s", line);
                            }
                            fflush(stdout);
                        }
                    }
                }
            } else {
                line[len++] = c;
                putchar(c);
                fflush(stdout);
            }
        }

        if (strcmp(line, "!!") == 0) {
            if (history[0] == '\0') { printf("No commands in history.\n"); continue; }
            printf("%s\n", history);
            strcpy(line, history);
        } else if (line[0] != '\0') {
            strcpy(history, line);
        }

        if (line[0] != '\0' && strcmp(line, "!!") != 0) {
            strncpy(histBuf[histCount % 5], line, 255);
            histCount++;
            histIndex = histCount;
        }

        char *args[64];
        int argc = 0;
        char *token = strtok(line, " \t");
        while (token != NULL && argc < 63) {
            args[argc++] = token;
            token = strtok(NULL, " \t");
        }
        args[argc] = NULL;

        int background = 0;
        if (argc > 0 && strcmp(args[argc - 1], "&") == 0) {
            args[argc - 1] = NULL;
            argc--;
            background = 1;
        }

        char *outfile = NULL;
        for (int i = 0; i < argc - 1; i++) {
            if (strcmp(args[i], ">") == 0) {
                outfile = args[i + 1];
                args[i] = NULL;
                argc = i;
                break;
            }
        }

        char *infile = NULL;
        for (int i = 0; i < argc - 1; i++) {
            if (strcmp(args[i], "<") == 0) {
                infile = args[i + 1];
                args[i] = NULL;
                argc = i;
                break;
            }
        }

        if (strcmp(args[0], "help") == 0) {
        printf("Help commands:\n");
        continue;
        }
        if (argc == 0) continue;




        if (strcmp(args[0], "exit") == 0) {
            printf("bye!\n");
            break;
        }

        if (strcmp(args[0], "cd") == 0) {
            const char *home = getenv("HOME");
            if (!home) home = "/";
            if (argc < 2 || strcmp(args[1], "~") == 0) {
                if (chdir(home) != 0) perror("cd");
            } else {
                char path[1024];
                if (args[1][0] == '~' && (args[1][1] == '/' || args[1][1] == '\0')) {
                    snprintf(path, sizeof(path), "%s%s", home, args[1] + 1);
                    if (chdir(path) != 0) perror("cd");
                } else {
                    if (chdir(args[1]) != 0) perror("cd");
                }
            }
            continue;
        }

        char *args1[64], *args2[64];
        int argc1 = 0, argc2 = 0, pipe_pos = -1;

        for (int i = 0; i < argc; i++) {
            if (strcmp(args[i], "|") == 0) { pipe_pos = i; break; }
        }

        if (pipe_pos >= 0) {
            for (int i = 0; i < pipe_pos; i++) args1[argc1++] = args[i];
            args1[argc1] = NULL;
            for (int i = pipe_pos + 1; i <= argc; i++) args2[argc2++] = args[i];

            int pipefd[2];
            if (pipe(pipefd) < 0) { perror("pipe"); exit(1); }

            pid_t pid1 = fork();
            if (pid1 < 0) { perror("fork"); exit(1); }
            if (pid1 == 0) {
                dup2(pipefd[1], STDOUT_FILENO);
                close(pipefd[0]); close(pipefd[1]);
                execvp(args1[0], args1);
                perror("execvp"); exit(1);
            }

            pid_t pid2 = fork();
            if (pid2 < 0) { perror("fork"); exit(1); }
            if (pid2 == 0) {
                dup2(pipefd[0], STDIN_FILENO);
                close(pipefd[0]); close(pipefd[1]);
                execvp(args2[0], args2);
                perror("execvp"); exit(1);
            }

            close(pipefd[0]); close(pipefd[1]);
            wait(NULL); wait(NULL);

        } else {
            pid_t pid = fork();
            if (pid < 0) { perror("fork"); exit(1); }
            if (pid == 0) {
                if (outfile) {
                    int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (fd < 0) { perror("open"); exit(1); }
                    dup2(fd, STDOUT_FILENO); close(fd);
                }
                if (infile) {
                    int fd = open(infile, O_RDONLY);
                    if (fd < 0) { perror("open"); exit(1); }
                    dup2(fd, STDIN_FILENO); close(fd);
                }
                execvp(args[0], args);
                perror("execvp"); exit(1);
            } else {
                if (!background) wait(NULL);
                else printf("[%d] running in background\n", pid);
            }
        }
    }

    return 0;
}
