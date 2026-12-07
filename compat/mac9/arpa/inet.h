#ifndef MAC9_ARPA_INET_H
#define MAC9_ARPA_INET_H

#include <sys/socket.h>

unsigned short htons(unsigned short hostshort);
unsigned long htonl(unsigned long hostlong);
unsigned short ntohs(unsigned short netshort);
unsigned long ntohl(unsigned long netlong);
unsigned long inet_addr(const char *cp);
char *inet_ntoa(struct in_addr in);

#endif
