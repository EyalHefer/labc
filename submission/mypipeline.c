#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main() {
    int fd[2];
    pid_t pid1, pid2;

    /* Arguments for the commands */
    char *ls_args[] = {"ls", "-lsa", NULL};
    char *tail_args[] = {"tail", "-n", "3", NULL};

    /* Step 1: Create a pipe */
    if (pipe(fd) == -1) {
        perror("pipe failed");
        exit(1);
    }

    /* Step 2: Fork first child (child1) */
    fprintf(stderr, "(parent_process>forking...)\n");
    pid1 = fork();

    if (pid1 == -1) {
        perror("fork failed");
        exit(1);
    }

    if (pid1 == 0) {
        /* Child1 process */
        fprintf(stderr, "(child1>redirecting stdout to the write end of the pipe...)\n");

        /* Step 3: Close stdout */
        close(STDOUT_FILENO);

        /* Step 4: Duplicate write-end to stdout */
        dup(fd[1]);

        /* Step 5: Close the duplicated fd */
        close(fd[1]);

        /* Close read-end (child1 doesn't need it) */
        close(fd[0]);

        /* Step 6: Execute "ls -lsa" */
        fprintf(stderr, "(child1>going to execute cmd: ls -lsa)\n");
        execvp("ls", ls_args);
        perror("execvp ls failed");
        _exit(1);
    }

    /* Parent process */
    fprintf(stderr, "(parent_process>created process with id: %d)\n", pid1);

    /* Step 7: Close write-end of pipe in parent */
    fprintf(stderr, "(parent_process>closing the write end of the pipe...)\n");
    close(fd[1]);

    /* Step 8: Fork second child (child2) */
    fprintf(stderr, "(parent_process>forking...)\n");
    pid2 = fork();

    if (pid2 == -1) {
        perror("fork failed");
        exit(1);
    }

    if (pid2 == 0) {
        /* Child2 process */
        fprintf(stderr, "(child2>redirecting stdin to the read end of the pipe...)\n");

        /* Step 9: Close stdin */
        close(STDIN_FILENO);

        /* Step 10: Duplicate read-end to stdin */
        dup(fd[0]);

        /* Step 11: Close the duplicated fd */
        close(fd[0]);

        /* Step 12: Execute "tail -n 3" */
        fprintf(stderr, "(child2>going to execute cmd: tail -n 3)\n");
        execvp("tail", tail_args);
        perror("execvp tail failed");
        _exit(1);
    }

    /* Parent process */
    fprintf(stderr, "(parent_process>created process with id: %d)\n", pid2);

    /* Step 13: Close read-end of pipe in parent */
    fprintf(stderr, "(parent_process>closing the read end of the pipe...)\n");
    close(fd[0]);

    /* Step 14: Wait for child processes */
    fprintf(stderr, "(parent_process>waiting for child processes to terminate...)\n");
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    fprintf(stderr, "(parent_process>exiting...)\n");
    return 0;
}
