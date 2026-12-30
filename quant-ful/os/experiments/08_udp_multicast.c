/* OS 08 — UDP multicast: how exchanges distribute market data (e.g. NASDAQ
 * TotalView-ITCH via MoldUDP64, CME MDP3). Sender & receiver in one program.
 * Concepts: IGMP join (IP_ADD_MEMBERSHIP), TTL, SO_RCVBUF sizing (drops when
 * full!), sequence numbers for gap detection + retransmission/snapshot recovery,
 * A/B line arbitration (same feed on two multicast groups — take first arrival).
 * Build: gcc -O2 08_udp_multicast.c -o mc && ./mc
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define GROUP "239.1.1.1"
#define PORT 46000
typedef struct __attribute__((packed)) { uint64_t seq; uint32_t px; uint32_t qty; char side; } Pkt;

int main(void) {
    int r = socket(AF_INET, SOCK_DGRAM, 0), one = 1;
    setsockopt(r, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = htonl(INADDR_ANY) };
    bind(r, (struct sockaddr*)&a, sizeof a);
    struct ip_mreq mreq; mreq.imr_multiaddr.s_addr = inet_addr(GROUP); mreq.imr_interface.s_addr = htonl(INADDR_LOOPBACK);
    if (setsockopt(r, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof mreq) < 0) { perror("join (no multicast route? try: sudo ip route add 239.0.0.0/8 dev lo)"); return 0; }
    struct timeval tv = { .tv_sec = 1 }; setsockopt(r, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);

    if (fork() == 0) {
        int s = socket(AF_INET, SOCK_DGRAM, 0); struct in_addr ifc = { htonl(INADDR_LOOPBACK) };
        setsockopt(s, IPPROTO_IP, IP_MULTICAST_IF, &ifc, sizeof ifc);
        unsigned char loop = 1; setsockopt(s, IPPROTO_IP, IP_MULTICAST_LOOP, &loop, sizeof loop);
        struct sockaddr_in g = { .sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = inet_addr(GROUP) };
        usleep(100000);
        for (uint64_t i = 1; i <= 1000; ++i) { if (i == 500) continue;   /* simulate a dropped packet */
            Pkt p = { i, 10000 + (uint32_t)i, 100, 'B' }; sendto(s, &p, sizeof p, 0, (struct sockaddr*)&g, sizeof g); }
        _exit(0);
    }
    uint64_t expect = 1; int got = 0, gaps = 0; Pkt p;
    while (recv(r, &p, sizeof p, 0) == sizeof p) {
        if (p.seq != expect) { printf("GAP detected: expected %lu got %lu -> request retransmit / snapshot\n", (unsigned long)expect, (unsigned long)p.seq); gaps++; }
        expect = p.seq + 1; got++;
    }
    wait(NULL);
    printf("received %d packets, %d gap(s)\n", got, gaps);
    return 0;
}
