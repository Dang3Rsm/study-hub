/* OS 01 — Processes: fork, exec, wait, zombies, copy-on-write.
 * Build: gcc -O2 -Wall 01_fork_exec_wait.c -o fork && ./fork
 * Concepts: PID/PPID, process address space duplicated lazily (COW: pages
 * shared read-only until written -> page fault -> copy), exit status, zombie
 * (exited but not wait()ed), orphan (parent died -> reparented to init/subreaper).
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int global = 100;

int main(void) {
    printf("parent pid=%d\n", getpid());
    fflush(stdout);                       /* else the buffered text is duplicated in the child! */
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }
    if (pid == 0) {                       /* child */
        global += 1;                      /* triggers COW copy of that page */
        printf("child pid=%d ppid=%d global=%d\n", getpid(), getppid(), global);
        execlp("echo", "echo", "  exec replaced child image with /bin/echo", (char*)NULL);
        perror("exec"); _exit(127);       /* only reached if exec fails */
    }
    int status;
    waitpid(pid, &status, 0);             /* reap -> no zombie */
    printf("parent: child exited code=%d, parent global still=%d\n", WEXITSTATUS(status), global);
    /* Try: comment out waitpid, add sleep(30), and run `ps -el | grep Z` in another terminal. */
    return 0;
}
