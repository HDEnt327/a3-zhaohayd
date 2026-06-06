#include "chat.h"

#ifndef MAX_CLIENTS
    #define MAX_CLIENTS 10000
#endif

#ifndef MAX_GROUPS
    #define MAX_GROUPS 2000
#endif

#define MAX_USERNAME 20
#define MAX_GROUPNAME 20


typedef struct{
    int fd;
    char *name;
    int group_id;
    int inbuf;
    char buf[MAX_MESSAGE_LENGTH];
    int has_name;
} client;

typedef struct{
    int max_members;
    char *name;
    client **members;
    int n_members;
} group;