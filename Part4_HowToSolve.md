# Part 4: History Mechanism

## What You Need to Know for TA

### Data Structure: Circular Queue
```c
#define HISTLEN 10
char* history[HISTLEN];  // Array of command strings
int history_start = 0;   // Index of oldest entry
int history_count = 0;   // Number of entries (max HISTLEN)
```

### How Circular Queue Works
- **Add new entry**:
  - If not full: `history[history_count++] = strdup(cmd)`
  - If full: free oldest, then `history[(history_start + history_count) % HISTLEN] = strdup(cmd)`
- **Get entry at index n**: `history[(history_start + n) % HISTLEN]`
- **O(1) operations**: No shifting needed!

### Commands
| Command | Action |
|---------|--------|
| history | Print all entries with indices |
| !! | Execute last command again |
| !n | Execute command at index n |

### Important Rules
1. Store **UNPARSED** command lines (original string)
2. "!!" and "!n" should **add the retrieved command** to history
3. Don't add "history", "!!", "!n" themselves to history
4. Invalid index -> print error, ignore command

### Implementation Flow

```c
// In main loop, after reading input:

if (strcmp(input, "history") == 0) {
    print_history();
    continue;  // Don't add to history
}

if (input[0] == '!') {
    char* cmd;
    if (input[1] == '!') {
        cmd = get_last_command();
    } else {
        int n = atoi(input + 1);
        cmd = get_command_at(n);
    }
    if (cmd == NULL) {
        fprintf(stderr, "Invalid history index\n");
        continue;
    }
    strcpy(input, cmd);  // Replace input with retrieved command
    add_to_history(input);  // Add retrieved command
}
else {
    add_to_history(input);  // Normal command
}

// Now parse and execute input...
```

## TA Questions

**Q: Why circular queue?**
A: O(1) insertion and deletion, fixed memory usage

**Q: Why store unparsed lines?**
A: Need original string for re-parsing (with pipes, redirects, etc.)

**Q: What if history is empty and user types "!!"?**
A: Print error message, don't crash

**Q: Should "history" command be added to history?**
A: No, only actual commands (non-history commands)
