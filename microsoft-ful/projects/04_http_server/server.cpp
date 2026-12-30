// Project 04 — Multithreaded HTTP/1.1 static file server in C++20 (POSIX sockets).
// Acceptor thread -> bounded queue of client fds -> fixed thread pool. Keep-alive, request parsing with limits,
// path-traversal protection, MIME types, /healthz with counters, graceful shutdown on SIGINT/SIGTERM.
// Usage: ./server <port> <root_dir> [threads]
#include <arpa/inet.h>
#include <atomic>
#include <condition_variable>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <filesystem>
#include <mutex>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <optional>
#include <poll.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <vector>
namespace fs = std::filesystem;

static std::atomic<bool> g_stop{false};
static std::atomic<long> g_requests{0}, g_conns{0}, g_errors{0};
extern "C" void on_signal(int) { g_stop = true; }

template <class T> class BlockingQueue {   // bounded: when full, the acceptor waits (backpressure)
    std::deque<T> q_; std::mutex m_; std::condition_variable not_empty_, not_full_; size_t cap_; bool closed_ = false;
public:
    explicit BlockingQueue(size_t cap) : cap_(cap) {}
    bool push(T v) { std::unique_lock l(m_); not_full_.wait(l, [&] { return q_.size() < cap_ || closed_; }); if (closed_) return false; q_.push_back(std::move(v)); not_empty_.notify_one(); return true; }
    std::optional<T> pop() { std::unique_lock l(m_); not_empty_.wait(l, [&] { return !q_.empty() || closed_; }); if (q_.empty()) return std::nullopt; T v = std::move(q_.front()); q_.pop_front(); not_full_.notify_one(); return v; }
    void close() { std::lock_guard l(m_); closed_ = true; not_empty_.notify_all(); not_full_.notify_all(); }
};

struct Request { std::string method, target, version; std::unordered_map<std::string, std::string> headers; };

static std::string lower(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }
static const char* reason(int code) {
    switch (code) { case 200: return "OK"; case 400: return "Bad Request"; case 403: return "Forbidden"; case 404: return "Not Found";
        case 405: return "Method Not Allowed"; case 408: return "Request Timeout"; case 413: return "Payload Too Large"; case 431: return "Request Header Fields Too Large";
        case 505: return "HTTP Version Not Supported"; default: return "Internal Server Error"; }
}
static std::string mime(const fs::path& p) {
    static const std::unordered_map<std::string, std::string> m{{".html", "text/html; charset=utf-8"}, {".htm", "text/html; charset=utf-8"}, {".txt", "text/plain; charset=utf-8"},
        {".css", "text/css"}, {".js", "text/javascript"}, {".json", "application/json"}, {".png", "image/png"}, {".jpg", "image/jpeg"}, {".svg", "image/svg+xml"}, {".md", "text/markdown; charset=utf-8"}};
    auto it = m.find(lower(p.extension().string())); return it == m.end() ? "application/octet-stream" : it->second;
}
static bool send_all(int fd, const char* p, size_t n) { while (n) { ssize_t w = ::send(fd, p, n, MSG_NOSIGNAL); if (w <= 0) return false; p += w; n -= w; } return true; }
static bool respond(int fd, int code, const std::string& ctype, const std::string& body, bool keep_alive, bool head_only = false) {
    std::ostringstream h;
    h << "HTTP/1.1 " << code << ' ' << reason(code) << "\r\nContent-Type: " << ctype << "\r\nContent-Length: " << body.size()
      << "\r\nConnection: " << (keep_alive ? "keep-alive" : "close") << "\r\nServer: msful/0.1\r\n\r\n";
    std::string s = h.str(); if (!head_only) s += body;
    if (code >= 400) ++g_errors;
    return send_all(fd, s.data(), s.size());
}
// Percent-decode; returns nullopt on malformed escapes or NUL bytes.
static std::optional<std::string> url_decode(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%') { if (i + 2 >= s.size() || !isxdigit((unsigned char)s[i + 1]) || !isxdigit((unsigned char)s[i + 2])) return std::nullopt;
            char c = (char)std::stoi(s.substr(i + 1, 2), nullptr, 16); if (c == '\0') return std::nullopt; out += c; i += 2; }
        else out += s[i];
    }
    return out;
}
// Parse one request from buf (which may hold more than one request: pipelining). Returns bytes consumed, 0 if incomplete, -code on error.
static long parse(const std::string& buf, Request& r) {
    constexpr size_t MAX_HEADER = 16 * 1024;
    size_t end = buf.find("\r\n\r\n");
    if (end == std::string::npos) return buf.size() > MAX_HEADER ? -431 : 0;   // still incomplete but already too big
    if (end > MAX_HEADER) return -431;                                          // complete, but over the limit
    std::istringstream in(buf.substr(0, end)); std::string line;
    if (!std::getline(in, line)) return -400;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::istringstream rl(line); if (!(rl >> r.method >> r.target >> r.version)) return -400;
    if (r.version != "HTTP/1.1" && r.version != "HTTP/1.0") return -505;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto c = line.find(':'); if (c == std::string::npos) return -400;
        std::string v = line.substr(c + 1); v.erase(0, v.find_first_not_of(" \t"));
        r.headers[lower(line.substr(0, c))] = v;
    }
    if (r.headers.count("content-length") && r.headers["content-length"] != "0") return -413;   // static server: no bodies accepted
    return (long)(end + 4);
}

// Closing a socket that still has unread input makes the kernel send RST, which can destroy the response we just sent
// (the client sees "connection reset" instead of our 4xx). Lingering close: stop writing, drain input briefly, then close.
static void lingering_close(int fd) {
    ::shutdown(fd, SHUT_WR); char sink[4096]; timeval tv{0, 200000}; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    for (int i = 0; i < 64 && ::recv(fd, sink, sizeof sink, 0) > 0; ++i) {}
    ::close(fd);
}

static void handle_client(int fd, const fs::path& root) {
    ++g_conns; std::string buf; char tmp[8192];
    timeval tv{5, 0}; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);   // idle keep-alive timeout
    int one = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
    for (;;) {
        Request r; long used;
        while ((used = parse(buf, r)) == 0) {
            ssize_t n = ::recv(fd, tmp, sizeof tmp, 0);
            if (n <= 0) { ::close(fd); return; }                                    // closed, timeout, or error
            buf.append(tmp, (size_t)n);
        }
        if (used < 0) { respond(fd, (int)-used, "text/plain", std::string(reason((int)-used)) + "\n", false); lingering_close(fd); return; }
        buf.erase(0, (size_t)used); ++g_requests;
        bool keep = r.version == "HTTP/1.1" ? lower(r.headers["connection"]) != "close" : lower(r.headers["connection"]) == "keep-alive";
        bool head = r.method == "HEAD";
        if (r.method != "GET" && !head) { keep &= respond(fd, 405, "text/plain", "only GET/HEAD\n", keep); if (!keep) break; continue; }
        std::string path = r.target.substr(0, r.target.find('?'));
        if (path == "/healthz") {
            std::string body = "{\"requests\":" + std::to_string(g_requests.load()) + ",\"connections\":" + std::to_string(g_conns.load()) + ",\"errors\":" + std::to_string(g_errors.load()) + "}\n";
            if (!respond(fd, 200, "application/json", body, keep, head) || !keep) break;
            continue;
        }
        auto dec = url_decode(path);
        if (!dec || dec->empty() || (*dec)[0] != '/') { respond(fd, 400, "text/plain", "bad path\n", false); break; }
        // Path traversal defence: canonicalise and require the result to stay under root (handles .., symlinks, //).
        std::error_code ec; fs::path full = fs::weakly_canonical(root / dec->substr(1), ec);
        auto [ri, fi] = std::mismatch(root.begin(), root.end(), full.begin(), full.end());
        if (ec || ri != root.end()) { if (!respond(fd, 403, "text/plain", "forbidden\n", keep) || !keep) break; continue; }
        if (fs::is_directory(full, ec)) full /= "index.html";
        int f = ::open(full.c_str(), O_RDONLY);
        struct stat st{};
        if (f < 0 || fstat(f, &st) != 0 || !S_ISREG(st.st_mode)) { if (f >= 0) ::close(f); if (!respond(fd, 404, "text/plain", "not found\n", keep) || !keep) break; continue; }
        std::string body((size_t)st.st_size, '\0'); ssize_t got = 0, n;
        while (got < st.st_size && (n = ::read(f, body.data() + got, (size_t)(st.st_size - got))) > 0) got += n;
        ::close(f);
        if (!respond(fd, 200, mime(full), body, keep, head) || !keep) break;
    }
    ::close(fd);
}

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: %s <port> <root_dir> [threads]\n", argv[0]); return 2; }
    int port = std::atoi(argv[1]); fs::path root = fs::canonical(argv[2]); int nthreads = argc > 3 ? std::atoi(argv[3]) : (int)std::thread::hardware_concurrency();
    struct sigaction sa{}; sa.sa_handler = on_signal; sigaction(SIGINT, &sa, nullptr); sigaction(SIGTERM, &sa, nullptr);
    int ls = ::socket(AF_INET, SOCK_STREAM, 0); int one = 1; setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::bind(ls, (sockaddr*)&a, sizeof a) || ::listen(ls, 512)) { std::perror("bind/listen"); return 1; }
    socklen_t al = sizeof a; getsockname(ls, (sockaddr*)&a, &al);
    std::printf("serving %s on http://127.0.0.1:%d with %d worker threads\n", root.c_str(), ntohs(a.sin_port), nthreads); std::fflush(stdout);

    BlockingQueue<int> q(1024); std::vector<std::thread> pool;
    for (int i = 0; i < nthreads; ++i) pool.emplace_back([&] { while (auto fd = q.pop()) handle_client(*fd, root); });
    while (!g_stop) {
        pollfd p{ls, POLLIN, 0};
        if (::poll(&p, 1, 200) <= 0) continue;                // wake periodically to notice g_stop
        int c = ::accept(ls, nullptr, nullptr); if (c < 0) continue;
        if (!q.push(c)) ::close(c);
    }
    std::puts("shutting down: finishing in-flight connections"); q.close();
    for (auto& t : pool) t.join();
    ::close(ls); std::printf("served %ld requests on %ld connections\n", g_requests.load(), g_conns.load());
}
