// OS 01 — Processes: fork, exec, wait, copy-on-write semantics, zombie and orphan.
// Build: make 01_process_lifecycle && ./01_process_lifecycle
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);   // unbuffered: children call _exit(), which would discard buffered output
    int x = 10;
    pid_t pid = fork();                        // returns 0 in child, child's pid in parent, -1 on error
    if (pid < 0) { perror("fork"); return 1; }
    if (pid == 0) { x += 5; printf("[child  %d] parent=%d x=%d (own copy; COW)\n", getpid(), getppid(), x); _exit(7); }
    int status; waitpid(pid, &status, 0);      // reap: without this the child stays a zombie
    printf("[parent %d] child %d exited code=%d, parent's x=%d (unchanged)\n", getpid(), pid, WEXITSTATUS(status), x);

    // fork() count puzzle: how many lines does this print? (answer: 4 = 2^2 processes)
    fflush(stdout);
    pid_t a = fork(), b = fork();
    printf("  puzzle: hello from pid %d\n", getpid()); fflush(stdout);
    if (b > 0) waitpid(b, NULL, 0);
    if (b == 0) _exit(0);
    if (a > 0) waitpid(a, NULL, 0);
    if (a == 0) _exit(0);

    // Zombie: child exits, parent hasn't waited yet -> state Z in ps
    pid_t z = fork();
    if (z == 0) _exit(0);
    usleep(100000);
    char cmd[64]; snprintf(cmd, sizeof cmd, "ps -o pid,stat,comm -p %d | tail -1", z);
    printf("zombie before wait: "); fflush(stdout); if (system(cmd) != 0) {}
    waitpid(z, NULL, 0);

    // exec replaces the process image (same pid). fork+exec = how shells launch programs.
    pid_t e = fork();
    if (e == 0) { execlp("echo", "echo", "  exec: I am echo, running in the child's pid", (char*)NULL); perror("exec"); _exit(127); }
    waitpid(e, NULL, 0);
    puts("Orphan: if a parent dies first, the child is re-parented to init/systemd (pid 1 or a subreaper) which reaps it.");
    return 0;
}
