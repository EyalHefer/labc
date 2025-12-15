#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <linux/limits.h>
#include "LineParser.h"

#define INPUT_MAX 2048
#define HISTLEN 10

/* Process status definitions */
#define TERMINATED -1
#define RUNNING 1
#define SUSPENDED 0

/* Process struct for process list */
typedef struct process {
    cmdLine* cmd;
    pid_t pid;
    int status;
    struct process *next;
} process;

/* Global variables */
int debug_mode = 0;
process* process_list = NULL;

/* History variables */
char* history[HISTLEN];
int history_start = 0;
int history_count = 0;

/* ==================== HISTORY FUNCTIONS ==================== */

void add_to_history(const char* cmd) {
    char* copy = strdup(cmd);
    /* Remove newline if present */
    size_t len = strlen(copy);
    if (len > 0 && copy[len-1] == '\n') {
        copy[len-1] = '\0';
    }

    if (history_count < HISTLEN) {
        history[history_count++] = copy;
    } else {
        /* Free oldest entry */
        free(history[history_start]);
        history[history_start] = copy;
        history_start = (history_start + 1) % HISTLEN;
    }
}

void print_history() {
    int i;
    for (i = 0; i < history_count; i++) {
        int idx = (history_start + i) % HISTLEN;
        printf("%d %s\n", i, history[idx]);
    }
}

char* get_history_cmd(int n) {
    if (n < 0 || n >= history_count) {
        return NULL;
    }
    int idx = (history_start + n) % HISTLEN;
    return history[idx];
}

char* get_last_history_cmd() {
    if (history_count == 0) {
        return NULL;
    }
    return get_history_cmd(history_count - 1);
}

void free_history() {
    int i;
    for (i = 0; i < history_count; i++) {
        int idx = (history_start + i) % HISTLEN;
        free(history[idx]);
    }
}

/* ==================== PROCESS LIST FUNCTIONS ==================== */

void addProcess(process** process_list, cmdLine* cmd, pid_t pid) {
    process* new_proc = (process*)malloc(sizeof(process));
    new_proc->cmd = cmd;
    new_proc->pid = pid;
    new_proc->status = RUNNING;
    new_proc->next = *process_list;
    *process_list = new_proc;
}

void updateProcessStatus(process* process_list, int pid, int status) {
    while (process_list != NULL) {
        if (process_list->pid == pid) {
            process_list->status = status;
            return;
        }
        process_list = process_list->next;
    }
}

void updateProcessList(process** process_list) {
    process* curr = *process_list;
    while (curr != NULL) {
        int status;
        int result = waitpid(curr->pid, &status, WNOHANG | WUNTRACED | WCONTINUED);

        if (result == -1) {
            curr->status = TERMINATED;
        } else if (result > 0) {
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                curr->status = TERMINATED;
            } else if (WIFSTOPPED(status)) {
                curr->status = SUSPENDED;
            } else if (WIFCONTINUED(status)) {
                curr->status = RUNNING;
            }
        }
        curr = curr->next;
    }
}

void printProcessList(process** process_list) {
    updateProcessList(process_list);

    printf("PID          Command      STATUS\n");

    process* curr = *process_list;
    process* prev = NULL;

    while (curr != NULL) {
        char* status_str;
        switch (curr->status) {
            case RUNNING: status_str = "Running"; break;
            case SUSPENDED: status_str = "Suspended"; break;
            case TERMINATED: status_str = "Terminated"; break;
            default: status_str = "Unknown"; break;
        }

        printf("%-12d %-12s %s\n", curr->pid, curr->cmd->arguments[0], status_str);

        prev = curr;
        curr = curr->next;
    }

    /* Remove terminated processes after printing */
    curr = *process_list;
    prev = NULL;

    while (curr != NULL) {
        if (curr->status == TERMINATED) {
            process* to_free = curr;
            if (prev == NULL) {
                *process_list = curr->next;
            } else {
                prev->next = curr->next;
            }
            curr = curr->next;
            freeCmdLines(to_free->cmd);
            free(to_free);
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
}

void freeProcessList(process* process_list) {
    while (process_list != NULL) {
        process* next = process_list->next;
        freeCmdLines(process_list->cmd);
        free(process_list);
        process_list = next;
    }
}

/* ==================== EXECUTE FUNCTIONS ==================== */

void execute(cmdLine *pCmdLine) {
    /* Handle built-in commands */

    /* cd command */
    if (strcmp(pCmdLine->arguments[0], "cd") == 0) {
        if (pCmdLine->argCount < 2) {
            fprintf(stderr, "cd: missing argument\n");
        } else {
            if (chdir(pCmdLine->arguments[1]) != 0) {
                perror("cd failed");
            }
        }
        return;
    }

    /* procs command */
    if (strcmp(pCmdLine->arguments[0], "procs") == 0) {
        printProcessList(&process_list);
        return;
    }

    /* zzzz command - suspend */
    if (strcmp(pCmdLine->arguments[0], "zzzz") == 0) {
        if (pCmdLine->argCount < 2) {
            fprintf(stderr, "zzzz: missing process id\n");
        } else {
            int pid = atoi(pCmdLine->arguments[1]);
            if (kill(pid, SIGSTOP) == -1) {
                perror("zzzz failed");
            } else {
                updateProcessStatus(process_list, pid, SUSPENDED);
            }
        }
        return;
    }

    /* kuku command - continue */
    if (strcmp(pCmdLine->arguments[0], "kuku") == 0) {
        if (pCmdLine->argCount < 2) {
            fprintf(stderr, "kuku: missing process id\n");
        } else {
            int pid = atoi(pCmdLine->arguments[1]);
            if (kill(pid, SIGCONT) == -1) {
                perror("kuku failed");
            } else {
                updateProcessStatus(process_list, pid, RUNNING);
            }
        }
        return;
    }

    /* blast command - terminate */
    if (strcmp(pCmdLine->arguments[0], "blast") == 0) {
        if (pCmdLine->argCount < 2) {
            fprintf(stderr, "blast: missing process id\n");
        } else {
            int pid = atoi(pCmdLine->arguments[1]);
            if (kill(pid, SIGINT) == -1) {
                perror("blast failed");
            } else {
                updateProcessStatus(process_list, pid, TERMINATED);
            }
        }
        return;
    }

    /* Check if this is a pipe command */
    if (pCmdLine->next != NULL) {
        /* Pipe: cmd1 | cmd2 */
        cmdLine* cmd1 = pCmdLine;
        cmdLine* cmd2 = pCmdLine->next;

        /* Error check: left side should not have output redirect */
        if (cmd1->outputRedirect != NULL) {
            fprintf(stderr, "Error: output redirect on left side of pipe\n");
            return;
        }

        /* Error check: right side should not have input redirect */
        if (cmd2->inputRedirect != NULL) {
            fprintf(stderr, "Error: input redirect on right side of pipe\n");
            return;
        }

        int fd[2];
        if (pipe(fd) == -1) {
            perror("pipe failed");
            return;
        }

        pid_t pid1 = fork();
        if (pid1 == -1) {
            perror("fork failed");
            return;
        }

        if (pid1 == 0) {
            /* Child1: execute left side */
            close(STDOUT_FILENO);
            dup(fd[1]);
            close(fd[1]);
            close(fd[0]);

            /* Handle input redirection for left side */
            if (cmd1->inputRedirect != NULL) {
                int fd_in = open(cmd1->inputRedirect, O_RDONLY);
                if (fd_in < 0) {
                    perror("open input file failed");
                    _exit(1);
                }
                dup2(fd_in, STDIN_FILENO);
                close(fd_in);
            }

            execvp(cmd1->arguments[0], cmd1->arguments);
            perror("execvp failed");
            _exit(1);
        }

        /* Parent: close write end */
        close(fd[1]);

        pid_t pid2 = fork();
        if (pid2 == -1) {
            perror("fork failed");
            return;
        }

        if (pid2 == 0) {
            /* Child2: execute right side */
            close(STDIN_FILENO);
            dup(fd[0]);
            close(fd[0]);

            /* Handle output redirection for right side */
            if (cmd2->outputRedirect != NULL) {
                int fd_out = open(cmd2->outputRedirect, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd_out < 0) {
                    perror("open output file failed");
                    _exit(1);
                }
                dup2(fd_out, STDOUT_FILENO);
                close(fd_out);
            }

            execvp(cmd2->arguments[0], cmd2->arguments);
            perror("execvp failed");
            _exit(1);
        }

        /* Parent: close read end */
        close(fd[0]);

        if (debug_mode) {
            fprintf(stderr, "PID1: %d, PID2: %d\n", pid1, pid2);
        }

        /* Add both pipe processes to the process list */
        char cmdStr1[INPUT_MAX] = "";
        char cmdStr2[INPUT_MAX] = "";
        int i;
        for (i = 0; i < cmd1->argCount; i++) {
            if (i > 0) strcat(cmdStr1, " ");
            strcat(cmdStr1, cmd1->arguments[i]);
        }
        for (i = 0; i < cmd2->argCount; i++) {
            if (i > 0) strcat(cmdStr2, " ");
            strcat(cmdStr2, cmd2->arguments[i]);
        }
        cmdLine* clonedCmd1 = parseCmdLines(cmdStr1);
        cmdLine* clonedCmd2 = parseCmdLines(cmdStr2);
        if (clonedCmd1) {
            addProcess(&process_list, clonedCmd1, pid1);
        }
        if (clonedCmd2) {
            addProcess(&process_list, clonedCmd2, pid2);
        }

        /* Wait based on blocking flag (on last command) */
        if (cmd2->blocking) {
            waitpid(pid1, NULL, 0);
            waitpid(pid2, NULL, 0);
        }

        return;
    }

    /* Regular command (no pipe) */
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork failed");
        return;
    }

    if (pid == 0) {
        /* Child process */

        /* Handle input redirection */
        if (pCmdLine->inputRedirect != NULL) {
            int fd_in = open(pCmdLine->inputRedirect, O_RDONLY);
            if (fd_in < 0) {
                perror("open input file failed");
                _exit(1);
            }
            dup2(fd_in, STDIN_FILENO);
            close(fd_in);
        }

        /* Handle output redirection */
        if (pCmdLine->outputRedirect != NULL) {
            int fd_out = open(pCmdLine->outputRedirect, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd_out < 0) {
                perror("open output file failed");
                _exit(1);
            }
            dup2(fd_out, STDOUT_FILENO);
            close(fd_out);
        }

        /* Execute the command */
        execvp(pCmdLine->arguments[0], pCmdLine->arguments);
        perror("execvp failed");
        _exit(1);
    } else {
        /* Parent process */
        if (debug_mode) {
            fprintf(stderr, "PID: %d\n", pid);
            fprintf(stderr, "Executing command: %s\n", pCmdLine->arguments[0]);
        }

        /* Add to process list - clone cmdLine with full command */
        char cmdStr[INPUT_MAX] = "";
        int i;
        for (i = 0; i < pCmdLine->argCount; i++) {
            if (i > 0) strcat(cmdStr, " ");
            strcat(cmdStr, pCmdLine->arguments[i]);
        }
        cmdLine* clonedCmd = parseCmdLines(cmdStr);
        if (clonedCmd) {
            addProcess(&process_list, clonedCmd, pid);
        }

        /* Wait for child if blocking */
        if (pCmdLine->blocking) {
            waitpid(pid, NULL, 0);
        }
    }
}

/* ==================== MAIN ==================== */

int main(int argc, char *argv[]) {
    char input[INPUT_MAX];
    char cwd[PATH_MAX];
    cmdLine *parsedLine;

    /* Check for -d flag */
    if (argc > 1 && strcmp(argv[1], "-d") == 0) {
        debug_mode = 1;
    }

    /* Main shell loop */
    while (1) {
        /* Display prompt with current working directory */
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("%s> ", cwd);
        } else {
            printf("> ");
        }

        /* Read input from user */
        if (fgets(input, INPUT_MAX, stdin) == NULL) {
            break;
        }

        /* Remove newline and carriage return */
        size_t len = strlen(input);
        if (len > 0 && input[len-1] == '\n') {
            input[len-1] = '\0';
            len--;
        }
        if (len > 0 && input[len-1] == '\r') {
            input[len-1] = '\0';
        }

        /* Skip empty lines */
        if (strlen(input) == 0) {
            continue;
        }

        /* Check for quit command */
        if (strcmp(input, "quit") == 0) {
            break;
        }

        /* Handle history command */
        if (strcmp(input, "history") == 0) {
            print_history();
            continue;
        }

        /* Handle !! and !n */
        if (input[0] == '!') {
            char* retrieved_cmd = NULL;

            if (input[1] == '!') {
                retrieved_cmd = get_last_history_cmd();
            } else {
                int n = atoi(input + 1);
                retrieved_cmd = get_history_cmd(n);
            }

            if (retrieved_cmd == NULL) {
                printf("Error: invalid history index\n");
                continue;
            }

            printf("%s\n", retrieved_cmd);
            strcpy(input, retrieved_cmd);
            add_to_history(input);
        } else {
            add_to_history(input);
        }

        /* Parse the input */
        parsedLine = parseCmdLines(input);

        /* Skip empty lines */
        if (parsedLine == NULL) {
            continue;
        }

        /* Execute the command */
        execute(parsedLine);

        /* Free the parsed line (but not if added to process list) */
        freeCmdLines(parsedLine);
    }

    /* Cleanup */
    freeProcessList(process_list);
    free_history();

    return 0;
}
