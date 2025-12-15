# Part 3: Process Manager

## What You Need to Know for TA

### Process States
```c
#define TERMINATED -1
#define RUNNING     1
#define SUSPENDED   0
```

### The Process Struct
```c
typedef struct process {
    cmdLine* cmd;           // The command
    pid_t pid;              // Process ID
    int status;             // RUNNING/SUSPENDED/TERMINATED
    struct process *next;   // Linked list
} process;
```

### Key Functions

**addProcess()** - Add new process to list after fork()
```c
void addProcess(process** list, cmdLine* cmd, pid_t pid) {
    process* new = malloc(sizeof(process));
    new->cmd = cmd;  // Store the cmdLine
    new->pid = pid;
    new->status = RUNNING;
    new->next = *list;
    *list = new;  // Insert at head
}
```

**updateProcessList()** - Check status of all processes
```c
void updateProcessList(process** list) {
    for each process p:
        int status;
        int result = waitpid(p->pid, &status, WNOHANG | WUNTRACED | WCONTINUED);

        if (result == -1)           // Process doesn't exist
            p->status = TERMINATED;
        else if (WIFEXITED(status) || WIFSIGNALED(status))
            p->status = TERMINATED;
        else if (WIFSTOPPED(status))
            p->status = SUSPENDED;
        else if (WIFCONTINUED(status))
            p->status = RUNNING;
}
```

**printProcessList()** - Print and clean up
1. Call updateProcessList() first
2. Print all processes
3. Delete TERMINATED processes from list

### Commands
| Command | Signal | Effect |
|---------|--------|--------|
| zzzz PID | SIGSTOP | Suspend process |
| kuku PID | SIGCONT | Resume process |
| blast PID | SIGINT | Terminate process |
| procs | - | Print process list |

### Important: waitpid Flags
- **WNOHANG**: Don't block, return immediately
- **WUNTRACED**: Also report stopped processes
- **WCONTINUED**: Also report continued processes

## TA Questions

**Q: Why WNOHANG?**
A: We don't want shell to block waiting - just check current status

**Q: When to delete terminated processes?**
A: After printing them once ("freshly terminated")

**Q: What happens to cmdLine when process terminates?**
A: Don't free it immediately if using for printing - free when removing from list
