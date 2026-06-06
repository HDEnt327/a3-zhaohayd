// common header file for chat server and client
// contains common includes, definitions, and function declarations
// serves as a protocol for server-client communication,
// especially find_network_newline

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <errno.h>
#include <stdbool.h>
#include <signal.h>
#include <poll.h>

#include "strops.h"

#define SYS "SYS"
#define OK "OK"
#define ERR "ERR"
#define CHAT "CHAT"
#define LIST "LIST"
#define HELP "HELP"
#define MEMBERS "MEMBERS"
#define HERE "HERE"

#ifndef PORT
    #define PORT 4242
#endif

#define MAX_MESSAGE_LENGTH 4096

int find_network_newline(const char *buf, int n);