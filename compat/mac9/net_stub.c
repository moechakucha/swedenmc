#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stddef.h>

int h_errno;

int socket(int domain, int type, int protocol) {
    (void)domain;
    (void)type;
    (void)protocol;
    errno = EAFNOSUPPORT;
    return -1;
}

int connect(int fd, const struct sockaddr *addr, socklen_t len) {
    (void)fd;
    (void)addr;
    (void)len;
    errno = ECONNREFUSED;
    return -1;
}

int bind(int fd, const struct sockaddr *addr, socklen_t len) {
    (void)fd;
    (void)addr;
    (void)len;
    errno = EAFNOSUPPORT;
    return -1;
}

int listen(int fd, int backlog) {
    (void)fd;
    (void)backlog;
    errno = EAFNOSUPPORT;
    return -1;
}

int accept(int fd, struct sockaddr *addr, socklen_t *len) {
    (void)fd;
    (void)addr;
    (void)len;
    errno = EAFNOSUPPORT;
    return -1;
}

int setsockopt(int fd, int level, int optname, const void *optval, socklen_t optlen) {
    (void)fd;
    (void)level;
    (void)optname;
    (void)optval;
    (void)optlen;
    errno = EAFNOSUPPORT;
    return -1;
}

int getsockopt(int fd, int level, int optname, void *optval, socklen_t *optlen) {
    (void)fd;
    (void)level;
    (void)optname;
    (void)optval;
    (void)optlen;
    errno = EAFNOSUPPORT;
    return -1;
}

int shutdown(int fd, int how) {
    (void)fd;
    (void)how;
    errno = EAFNOSUPPORT;
    return -1;
}

long send(int fd, const void *buf, size_t len, int flags) {
    (void)fd;
    (void)buf;
    (void)len;
    (void)flags;
    errno = EAFNOSUPPORT;
    return -1;
}

long recv(int fd, void *buf, size_t len, int flags) {
    (void)fd;
    (void)buf;
    (void)len;
    (void)flags;
    errno = EAFNOSUPPORT;
    return -1;
}

int dup(int fd) {
    (void)fd;
    errno = EMFILE;
    return -1;
}

int getaddrinfo(const char *node, const char *service, const struct addrinfo *hints,
                struct addrinfo **res) {
    (void)node;
    (void)service;
    (void)hints;
    if (res)
        *res = NULL;
    return EAI_FAIL;
}

void freeaddrinfo(struct addrinfo *res) { (void)res; }

const char *gai_strerror(int errcode) {
    (void)errcode;
    return "address lookup unavailable";
}

unsigned short htons(unsigned short hostshort) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return (unsigned short)((hostshort << 8) | (hostshort >> 8));
#else
    return hostshort;
#endif
}

unsigned long htonl(unsigned long hostlong) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return ((hostlong & 0x000000ffUL) << 24) | ((hostlong & 0x0000ff00UL) << 8) |
           ((hostlong & 0x00ff0000UL) >> 8) | ((hostlong & 0xff000000UL) >> 24);
#else
    return hostlong;
#endif
}

unsigned short ntohs(unsigned short netshort) { return htons(netshort); }

unsigned long ntohl(unsigned long netlong) { return htonl(netlong); }

unsigned long inet_addr(const char *cp) {
    (void)cp;
    return 0xffffffffUL;
}

char *inet_ntoa(struct in_addr in) {
    static char buf[16];
    (void)in;
    buf[0] = '0';
    buf[1] = 0;
    return buf;
}
