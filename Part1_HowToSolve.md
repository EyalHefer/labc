# Part 1: Pipes Exercise (mypipeline.c)

## What You Need to Know for TA

### What is a Pipe?
- A **pipe** is a unidirectional communication channel between processes
- Has two ends: **read-end** (fd[0]) and **write-end** (fd[1])
- Data written to write-end can be read from read-end
- Created using `pipe(int fd[2])`

### Key System Calls
1. **pipe(fd)** - Creates a pipe, fd[0]=read, fd[1]=write
2. **fork()** - Creates child process (returns 0 in child, pid in parent)
3. **dup(fd)** - Duplicates fd to lowest available descriptor
4. **close(fd)** - Closes file descriptor
5. **execvp(cmd, args)** - Replaces process with new program

### Why Close Pipe Ends?
- **Write-end must be closed** in all processes that don't write
- Otherwise, read-end never receives EOF (reader hangs forever!)
- **Read-end must be closed** in processes that don't read (good practice)

## The Algorithm (ls -lsa | tail -n 3)

```
1. Create pipe: pipe(fd)
2. Fork child1:
   - Close stdout (fd 1)
   - dup(fd[1]) -> becomes new stdout
   - Close fd[1] (already duplicated)
   - execvp("ls", ["ls", "-lsa", NULL])
3. Parent: Close fd[1] (write-end)
4. Fork child2:
   - Close stdin (fd 0)
   - dup(fd[0]) -> becomes new stdin
   - Close fd[0] (already duplicated)
   - execvp("tail", ["tail", "-n", "3", NULL])
5. Parent: Close fd[0] (read-end)
6. Parent: wait for child1, then child2
```

## Important Questions TA May Ask

**Q: What does `ls -lsa` do?**
A: Lists files in long format (-l), including hidden files (-a), with size in blocks (-s)

**Q: What does `tail -n 3` do?**
A: Shows last 3 lines of input

**Q: What happens if you don't close write-end in parent?**
A: tail never gets EOF, hangs forever waiting for more input

**Q: Why use dup() and not dup2()?**
A: dup() automatically uses lowest available fd. After closing stdout (fd 1), dup() will use fd 1.

**Q: Order of wait()?**
A: Wait for child1 first, then child2 (order of execution)
