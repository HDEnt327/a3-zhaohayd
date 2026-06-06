#include "chat.h"

char buf[MAX_MESSAGE_LENGTH];
int inbuf = 0;


// -------------------------------------
// "normal" shutdown code from internet
volatile sig_atomic_t running = 1;
void handle_signal(int sig) {
    (void)sig;
    running = 0;
}
// -------------------------------------

// find CRLF position, specifically position of \n + 1
// this is the code used in lab10
int find_network_newline(const char *buf, int n) {
    for (int i = 0; i < n - 1; i++) {
        if (buf[i] == '\r' && buf[i + 1] == '\n') {
            return i + 2;
        }
    }
    return -1;
}

// write CRLF line
void send_line(int sock_fd, char *message){
    char *msg = format_string("%s\r\n", message);
    write(sock_fd, msg, strlen(msg));
    free(msg);
}

// print formatted list of groups
void print_group_list(char *list){
    char **g_list = split(list, ", ");
    int i = 0;
    char *group_id = "Group ID";
    char *group_name = "Group Name";
    printf("\n%-10s - %20s\n", group_id, group_name);
    while (g_list[i] != NULL){
        printf("%-10d - %20s\n", i, g_list[i]);
        i++;
    }
    if (i == 0){
        printf("No groups available.\n");
    }
    free(g_list);
}

// determine client output based on server response
void handle_server_response(char *line){
    if (strncmp(line, SYS, 3) == 0){
        printf("%s\n", line + 4);
    }
    else if (strncmp(line, OK, 2) == 0){
        printf("%s\n", line + 3);
    }
    else if (strncmp(line, ERR, 3) == 0){
        fprintf(stderr, "%s\n", line + 4);
    }
    else if (strncmp(line, CHAT, 4) == 0){
        printf("%s\n", line + 5);
    }
    else if (strncmp(line, LIST, 4) == 0){
        print_group_list(line + 5);
    }
    else if (strncmp(line, HELP, 4) == 0){
        printf("\n%s\n", line + 5);
    }
    else if (strncmp(line, MEMBERS, 7) == 0){
        printf("\nMembers in group:\n%s\n", line + 8);
    }
    else if (strncmp(line, HERE, 4) == 0){
        printf("\nOnline users:\n%s\n", line + 5);
    }
    else{
        fprintf(stderr, "Unknown server response: %s\n", line);
    }
}

void process_complete_lines(){
    int pos;
    while ((pos = find_network_newline(buf, inbuf)) >= 0){
        char line[MAX_MESSAGE_LENGTH];
        memcpy(line, buf, pos - 2);
        line[pos - 2] = '\0';
        handle_server_response(line);

        int remaining = inbuf - pos;
        memmove(buf, buf + pos, remaining);
        inbuf = remaining;
    }
}

int read_server_buffer(int sock_fd){
    int room = MAX_MESSAGE_LENGTH - inbuf;
    if (room <= 0){
        fprintf(stderr, "Buffer overflow, exiting.\n");
        close(sock_fd);
        exit(1);
    }
    int n = read(sock_fd, buf + inbuf, sizeof(buf) - inbuf);
    if (n < 0){
        // no data yet, wait for the next select event
        if (errno == EAGAIN || errno == EWOULDBLOCK){
            return 0;
        }
        perror("read");
        close(sock_fd);
        exit(1);
    }
    else if (n == 0){
        printf("Server closed connection, exiting.\n");
        close(sock_fd);
        exit(0);
    }
    inbuf += n;
    process_complete_lines();
    return 0;
}



// client startup!
int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s hostname\n", argv[0]);
        exit(1);
    }

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0){
        perror("socket");
        exit(1);
    }

    struct sockaddr_in serveraddr;
    memset(&serveraddr, 0, sizeof(serveraddr));
    serveraddr.sin_family = AF_INET;
    serveraddr.sin_port = htons(PORT);

    struct addrinfo *result;

    int ret = getaddrinfo(argv[1], NULL, NULL, &result);

    // -------------------------------------
    // getaddrinfo error check code from internet
    if (ret != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(ret));
        close(sock_fd);
        exit(1);
    }
    // -------------------------------------

    serveraddr.sin_addr = ((struct sockaddr_in *)(result->ai_addr))->sin_addr;
    freeaddrinfo(result);

    if (connect(sock_fd, (struct sockaddr *)&serveraddr, sizeof(serveraddr)) < 0){
        perror("connect");
        close(sock_fd);
        exit(1);
    }

    printf("Connected to the chat server.\n");

    // client uses select to wait for I/O multiplexing,
    // waiting input from either stdin or server socket.
    while (running){
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(STDIN_FILENO, &read_fds);
        FD_SET(sock_fd, &read_fds);

        int nfds = (sock_fd > STDIN_FILENO) ? sock_fd : STDIN_FILENO;

        if (select(nfds + 1, &read_fds, NULL, NULL, NULL) < 0){
            if (errno == EINTR) {
                continue; // Interrupted by signal, check running flag
            }
            perror("select");
            close(sock_fd);
            exit(1);
        }

        if (FD_ISSET(sock_fd, &read_fds)){
            // read from server
            read_server_buffer(sock_fd);
        }

        if (FD_ISSET(STDIN_FILENO, &read_fds)){
            // read from stdin, send to server
            char input[MAX_MESSAGE_LENGTH];
            if (fgets(input, sizeof(input), stdin) == NULL){
                printf("EOF on stdin, exiting.\n");
                break;
            }
            int n = strlen(input);
            if (input[n - 1] == '\n'){
                input[n - 1] = '\0';
            }
            send_line(sock_fd, input);
        }
    }

    close(sock_fd);
    return 0;

}

