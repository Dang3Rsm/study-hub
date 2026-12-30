/* OS 05 — Signals: SIGINT handler for graceful shutdown, async-signal-safety,
 * SIGALRM timer, why you must only set a volatile sig_atomic_t flag in handlers.
 * Build: gcc -O2 05_signals_timers.c -o sig && ./sig   (press Ctrl+C or wait 2s)
 */
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t stop = 0, ticks = 0;
static void on_int(int s) { (void)s; stop = 1; }               /* only async-signal-safe things here: no printf/malloc! */
static void on_alarm(int s) { (void)s; ticks++; if (ticks >= 4) stop = 1; }

int main(void) {
    struct sigaction sa; memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_int; sigaction(SIGINT, &sa, NULL); sigaction(SIGTERM, &sa, NULL);
    sa.sa_handler = on_alarm; sigaction(SIGALRM, &sa, NULL);
    ualarm(500000, 500000);                                    /* SIGALRM every 0.5s */
    long loops = 0;
    while (!stop) { pause(); loops++; }                         /* sleep until a signal arrives */
    printf("graceful shutdown after %d ticks (%ld wakeups): flush logs, cancel open orders, close sockets\n", (int)ticks, loops);
    return 0;
}
