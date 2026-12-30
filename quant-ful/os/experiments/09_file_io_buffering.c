/* OS 09 — File I/O: syscalls vs stdio buffering, page cache, fsync, O_DIRECT.
 * Build: gcc -O2 09_file_io_buffering.c -o io && ./io
 * Lesson: 1 syscall per small write is very slow -> batch/buffer. Logging in
 * trading systems: binary records into an mmap'd file / ring buffer, flushed
 * by a background thread on a non-critical core.
 */
#include <fcntl.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

static double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }

int main(void) {
    const int N = 200000; const char rec[32] = "1700000000,AAPL,190.25,100,B\n";
    double t0 = now_ms();
    int fd = open("/tmp/io_raw.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    for (int i = 0; i < N; ++i) write(fd, rec, 29);
    close(fd);
    double t1 = now_ms();
    FILE* f = fopen("/tmp/io_stdio.log", "w");
    for (int i = 0; i < N; ++i) fwrite(rec, 1, 29, f);   /* buffered in user space (4-8KB) */
    fclose(f);
    double t2 = now_ms();
    fd = open("/tmp/io_raw.log", O_WRONLY); write(fd, rec, 29); fsync(fd); close(fd);
    double t3 = now_ms();
    printf("raw write() x%d: %.1f ms | fwrite (buffered): %.1f ms | one fsync: %.2f ms\n", N, t1 - t0, t2 - t1, t3 - t2);
    printf("write() returns when data is in the PAGE CACHE, not on disk. fsync forces it to storage.\n");
    unlink("/tmp/io_raw.log"); unlink("/tmp/io_stdio.log");
    return 0;
}
