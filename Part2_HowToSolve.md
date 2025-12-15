# Part 2: Pipe in Shell

## What You Need to Know for TA

### How LineParser Handles Pipes
- `parseCmdLines("ls | grep .c")` returns a **linked list** of cmdLine structs
- First node: "ls", second node: "grep .c"
- Connected via `cmdLine->next`

### Shell Pipe Implementation
Same logic as Part 1, but commands come from parsed input.

### Error Cases (Must Handle!)
1. **Left side has output redirect** (`ls > file | grep`) = ERROR
   - Output should go to pipe, not file
2. **Right side has input redirect** (`ls | grep < file`) = ERROR
   - Input should come from pipe, not file

### Valid Combined Usage
`cat < in.txt | tail -n 2 > out.txt` is VALID:
- Left side input redirect: OK (file -> cat -> pipe)
- Right side output redirect: OK (pipe -> tail -> file)

## The Algorithm

```c
if (pCmdLine->next != NULL) {  // Has pipe
    // Check for errors
    if (pCmdLine->outputRedirect) ERROR;
    if (pCmdLine->next->inputRedirect) ERROR;

    // Create pipe
    pipe(fd);

    // Fork child1 (left side)
    if (fork() == 0) {
        close(STDOUT_FILENO);
        dup(fd[1]);
        close(fd[1]);
        close(fd[0]);  // child1 doesn't read
        // handle input redirect if exists
        execvp(...);
    }

    close(fd[1]);  // parent closes write

    // Fork child2 (right side)
    if (fork() == 0) {
        close(STDIN_FILENO);
        dup(fd[0]);
        close(fd[0]);
        // handle output redirect if exists
        execvp(...);
    }

    close(fd[0]);  // parent closes read
    waitpid(pid1); waitpid(pid2);
}
```

## TA Questions

**Q: Why check for output redirect on left side?**
A: If left side redirects output to file, nothing goes into pipe - logical error

**Q: Can a pipe command run in background?**
A: Yes, check `blocking` flag on last command in chain
