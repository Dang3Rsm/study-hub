/* OS 07 — Networking: non-blocking TCP server with epoll (Linux's scalable
 * readiness API) + an in-process client measuring RTT. TCP_NODELAY disables
 * Nagle's algorithm (essential for low latency order entry).
 * Build: gcc -O2 07_epoll_tcp_echo.c -o echo && ./echo
 * Topics: socket/bind/listen/accept, non-blocking I/O, edge vs level triggered,
 * select vs poll vs epoll vs io_uring, kernel bypass (DPDK, Solarflare onload/ef_vi).
 */
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define PORT 45999
static double now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e9 + t.tv_nsec; }
static int cmp(const void* a, const void* b) { double x = *(double*)a, y = *(double*)b; return (x > y) - (x < y); }

static void server(void) {
    int ls = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
    bind(ls, (struct sockaddr*)&a, sizeof a); listen(ls, 16);
    int ep = epoll_create1(0);
    struct epoll_event ev = { .events = EPOLLIN, .data.fd = ls }, evs[16];
    epoll_ctl(ep, EPOLL_CTL_ADD, ls, &ev);
    for (;;) {
        int n = epoll_wait(ep, evs, 16, -1);
        for (int i = 0; i < n; ++i) {
            int fd = evs[i].data.fd;
            if (fd == ls) {
                int c = accept(ls, NULL, NULL);
                setsockopt(c, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
                fcntl(c, F_SETFL, O_NONBLOCK);
                ev.events = EPOLLIN; ev.data.fd = c; epoll_ctl(ep, EPOLL_CTL_ADD, c, &ev);
            } else {
                char buf[256]; ssize_t r = read(fd, buf, sizeof buf);
                if (r <= 0) { close(fd); _exit(0); }
                write(fd, buf, r);
            }
        }
    }
}

int main(void) {
    pid_t pid = fork();
    if (pid == 0) server();
    usleep(100000);
    int s = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
    if (connect(s, (struct sockaddr*)&a, sizeof a) != 0) { perror("connect"); return 1; }
    enum { N = 20000 }; static double lat[N]; char msg[64] = "8=FIX.4.4|35=D|55=AAPL|54=1|38=100|44=190.25|", in[64];
    for (int i = 0; i < N; ++i) {
        double t0 = now_ns(); write(s, msg, 48);
        int got = 0; while (got < 48) got += read(s, in + got, 48 - got);
        lat[i] = now_ns() - t0;
    }
    close(s); waitpid(pid, NULL, 0);
    qsort(lat, N, sizeof(double), cmp);
    printf("loopback TCP RTT (kernel stack): p50=%.1fus p99=%.1fus max=%.1fus\n", lat[N / 2] / 1e3, lat[N * 99 / 100] / 1e3, lat[N - 1] / 1e3);
    printf("Kernel-bypass NICs (Solarflare/ExaNIC/Mellanox VMA) get ~1-2us wire-to-wire; FPGAs < 1us.\n");
    return 0;
}
