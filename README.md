# CG-Shell

A small Unix shell written in C, built from scratch as a class project for my Operating Systems course and since expanded on my own. It started as the standard "fork/exec/wait" shell assignment and has grown to include raw-mode line editing, command history (both `!!` and arrow-key recall), pipes, redirection, and background jobs.

It's intentionally a single ~250-line file — the goal is to keep the whole thing readable in one sitting while I keep building it out.

## Features

- Interactive prompt showing the current directory (`~` when at `$HOME`)
- Raw-mode line editing: backspace and up/down arrow history recall
- `!!` to repeat the last command
- Builtins: `cd`, `help`, `exit`
- External commands via `fork` + `execvp`
- Single pipe (`cmd1 | cmd2`)
- Output redirection (`>`) and input redirection (`<`)
- Background execution (`&`)

## Build & Run

```sh
make          # compiles ./cg-shell
./cg-shell    # run it
make clean    # remove the binary
```

## Learning More / Where This Came From

If you want to go deeper on how shells like this work, or build your own from a different angle, these are solid next steps:

- [Write a Shell in C — Stephen Brennan](https://brennan.io/2015/01/16/write-a-shell-in-c/) — the classic minimal-shell tutorial; very close in spirit to how this project started.
- [CodeCrafters: Build Your Own Shell](https://codecrafters.io/challenges/shell) — a guided, test-driven challenge for building a POSIX-compliant shell incrementally.
- [GNU C Library Manual — Job Control](https://www.gnu.org/software/libc/manual/html_node/Job-Control.html) — the real reference for how a shell should manage process groups, foreground/background jobs, and signals (this shell doesn't do this properly yet — see Roadmap).
- man pages for the core syscalls this shell is built on: [`fork(2)`](https://man7.org/linux/man-pages/man2/fork.2.html), [`execve(2)`](https://man7.org/linux/man-pages/man2/execve.2.html), [`pipe(2)`](https://man7.org/linux/man-pages/man2/pipe.2.html), [`dup2(2)`](https://man7.org/linux/man-pages/man2/dup2.2.html), [`waitpid(2)`](https://man7.org/linux/man-pages/man2/waitpid.2.html), [`termios(3)`](https://man7.org/linux/man-pages/man3/termios.3.html).
- [POSIX Shell & Utilities spec — Shell Command Language](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/V3_chap02.html) — the actual grammar real shells implement, useful once you want quoting, globbing, and multiple pipes to behave "correctly."

## Roadmap: Making It My Own

Rough order from quick wins to bigger rewrites. Check these off as I go.

**Quick wins**
- [ ] Add `pwd`, `echo`, and `export`/`unset` builtins
- [ ] Track and expose the last exit status (`$?`)
- [ ] Persist history to a file (e.g. `~/.cg_shell_history`) so it survives across sessions
- [ ] Fix the bug where redirection (`<`/`>`) is silently dropped when a pipe is also present

**Medium**
- [ ] Support arbitrary-length pipelines (`cmd1 | cmd2 | cmd3 | ...`), not just one pipe
- [ ] Add basic quoting/escaping to the tokenizer (`"two words"`, `\ `) instead of splitting on raw whitespace
- [ ] Environment variable expansion (`$HOME`, `$PATH`, etc.) in commands
- [ ] Replace fixed-size buffers (`line[256]`, `args[64]`, 5-slot history) with dynamically growable ones

**Bigger rewrites**
- [ ] Real job control: a job table, `jobs`, `fg`, `bg`, and proper `SIGCHLD`/`SIGINT`/`SIGTSTP` handling
- [ ] Config/rc file support on startup (aliases, env vars, prompt customization)
- [ ] Tab completion for commands and paths
- [ ] Scripting support (reading commands from a file, `if`/`for` control flow) if you want to go full POSIX
