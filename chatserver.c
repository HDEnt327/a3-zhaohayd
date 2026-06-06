#include "chatserver.h"

client *clients [MAX_CLIENTS];
int n_clients = 0;

group *groups [MAX_GROUPS];
int n_groups = 0;

// -------------------------------------
// we learned about signal handling but i wasn't exactly sure
// how to implement the graceful shutdown so:
// "normal" shutdown code from internet
// https://stackoverflow.com/questions/4217037/catch-ctrl-c-in-c
volatile sig_atomic_t running = 1;
void handle_signal(int sig) {
    (void)sig;
    running = 0;
}
// -------------------------------------


// free all clients and groups
void deallocate_all() {
    for (int i = 0; i < n_clients; i++){
        close(clients[i]->fd);
        free(clients[i]->name);
        free(clients[i]);
    }
    for (int j = 0; j < n_groups; j++){
        free(groups[j]->name);
        free(groups[j]->members);
        free(groups[j]);
    }
}

// write CRLF line
void send_line(int fd, const char *type, const char *message){
    char result[MAX_MESSAGE_LENGTH];
    snprintf(result, sizeof(result), "%s %s\r\n", type, message);
    write(fd, result, strlen(result));
}


// add client
client *add_client(int fd) {
    client *c = malloc(sizeof(client));
    c->fd = fd;
    c->name = malloc(21 * sizeof(char));
    c->name[0] = '\0';
    c->group_id = -1;
    c->inbuf = 0;
    c->has_name = 0;
    memset(c->buf, 0, MAX_MESSAGE_LENGTH);
    clients[n_clients++] = c;
    return c;
}

// update group state (remove group if empty)
int update_group_state(int group_id){
    if (groups[group_id]->n_members == 0){
        free(groups[group_id]->name);
        free(groups[group_id]->members);
        free(groups[group_id]);
        groups[group_id] = NULL;
        for (int i = group_id; i < n_groups - 1; i++){
            groups[i] = groups[i + 1];
        }
        n_groups--;
    }
    return 0;
}

// broadcast message to group
int broadcast_message(int group_id, char *message, client *c){
    for (int i = 0; i < groups[group_id]->n_members; i++){
        if (groups[group_id]->members[i]->fd != c->fd){
            char *b_msg = format_string("%s -> %s", c->name, message);
            send_line(groups[group_id]->members[i]->fd, CHAT, b_msg);
            free(b_msg);
        }
    }
    return 0;
}

// leave group, return 0 if successful, 1 if client not found in group
int leave_group(client *c){
    int group_id = c->group_id;
    for (int i = 0; i < groups[group_id]->n_members; i++){
        if (groups[group_id]->members[i]->fd == c->fd){
            groups[group_id]->members[i] = NULL;
            for (int j = i; j < groups[group_id]->n_members - 1; j++){
                groups[group_id]->members[j] = groups[group_id]->members[j + 1];
            }
            groups[group_id]->n_members--;
            c->group_id = -1;
            char *leave_message = format_string("%s has left the group.", c->name);
            broadcast_message(group_id, leave_message, c);
            free(leave_message);
            update_group_state(group_id);
            return 0;
        }
    }
    return 1;
}

// remove client and close client socket
void remove_client(client *c){
    if (c->group_id != -1){
        leave_group(c);
    }
    int index = -1;
    for (int i = 0; i < n_clients; i++){
        if (clients[i]->fd == c->fd){
            index = i;
            break;
        }
    }
    if (index == -1){
        return;
    }
    close(c->fd);
    free(clients[index]->name);
    free(clients[index]);
    for (int j = index; j < n_clients - 1; j++){
        clients[j] = clients[j + 1];
    }
    n_clients--;
}

// join group
int join_group(int g_index, client *c){
    if (g_index > MAX_GROUPS - 1 || g_index < 0 || groups[g_index] == NULL){
        return 1;
    }
    if (groups[g_index]->n_members >= groups[g_index]->max_members){
        return 2;
    }
    groups[g_index]->members[groups[g_index]->n_members++] = c;
    c->group_id = g_index;
    char *join_message = format_string("%s has joined the group.", c->name);
    broadcast_message(g_index, join_message, c);
    free(join_message);
    return 0;
}



// create group, return 0 if successful, 1 if max members too high, 2 if group name already exists
int create_group(char* group_name, int max_members){
    if (max_members > MAX_CLIENTS){
        return 1;
    }
    if (n_groups >= MAX_GROUPS){
        return 3;
    }
    if (strlen(group_name) > MAX_GROUPNAME){
        return 4;
    }
    for (int i = 0; i < MAX_GROUPS; i++){
        if (groups[i] != NULL && strcmp(group_name, groups[i]->name) == 0){
            return 2;
        }
    }
    group *g = malloc(sizeof(group));
    g->max_members = max_members;
    g->name = malloc((strlen(group_name) + 1) * sizeof(char));
    strncpy(g->name, group_name, strlen(group_name));
    g->name[strlen(group_name)] = '\0';
    g->members = malloc(max_members * sizeof(client*));
    memset(g->members, 0, max_members * sizeof(client*));
    g->n_members = 0;
    groups[n_groups++] = g;
    return 0;
}

// get formatted group list string for client output, caller is responsible for freeing
char *get_group_list(){
    char **group_names = malloc(n_groups * sizeof(char*));
    int count = 0;
    for (int i = 0; i < n_groups; i++){
        if (groups[i] != NULL){
            group_names[count] = groups[i]->name;
            count++;
        }
    }
    char *result = join(group_names, ", ", count);
    free(group_names);
    return result;
}

// get formatted client list string for client output, caller is responsible for freeing
char *get_client_list(){
    char **client_names = malloc(n_clients * sizeof(char*));
    for (int i = 0; i < n_clients; i++){
        client_names[i] = clients[i]->name;
    }
    char *result = join(client_names, "\n", n_clients);
    free(client_names);
    return result;
}

// who's here?
char *get_group_members(int group_id){
    if (group_id > MAX_GROUPS - 1 || group_id < 0 || groups[group_id] == NULL){
        return NULL;
    }
    if (groups[group_id]->n_members == 0){
        return "No members in this group.";
    }
    char **member_names = malloc(groups[group_id]->n_members * sizeof(char*));
    for (int i = 0; i < groups[group_id]->n_members; i++){
        member_names[i] = groups[group_id]->members[i]->name;
    }
    char *result = join(member_names, "\n", groups[group_id]->n_members);
    free(member_names);
    return result;
}

// find CRLF position, specifically position of \n + 1
// from lab10
int find_network_newline(const char *buf, int n) {
    for (int i = 0; i < n - 1; i++) {
        if (buf[i] == '\r' && buf[i + 1] == '\n') {
            return i + 2;
        }
    }
    return -1;
}

// check if name already exists among clients, excluding the client itself
int check_name_exists(char *name, client *c){
    for (int i = 0; i < n_clients; i++){
        if (clients[i]->fd != c->fd && clients[i]->has_name && strcmp(clients[i]->name, name) == 0){
            return 1;
        }
    }
    return 0;
}

// handle client message
int handle_client(client *c, char *message) {
    // handle commands
    if (message[0] == '/'){
        // help command
        if (strncmp(message, "/help", 5) == 0){
            char *commands[] = {"/help", "/join <group_id>", "/listgroups", "/creategroup <name> <capacity>", "/leave", "/here", "/members <group_id>"};
            char *descriptions[] = {"show this list", "join a group", "list available groups", "create a new group", "leave the current group", "list online users (or group members if in a group)", "list users in group_id"};
            char *help_list = malloc(MAX_MESSAGE_LENGTH * sizeof(char));
            memset(help_list, 0, MAX_MESSAGE_LENGTH * sizeof(char));
            for (int i = 0; i < 7; i++){
                char *line = format_string("%-30s: %s\n", commands[i], descriptions[i]);
                strncat(help_list, line, strlen(line));
                free(line);
            }
            send_line(c->fd, HELP, help_list);
            free(help_list);
            return 0;
        }

        // list groups
        if (strncmp(message, "/listgroups", 11) == 0){
            char *response = get_group_list();
            send_line(c->fd, LIST, response);
            free(response);
            return 0;
        }

        // join group
        if (strncmp(message, "/join ", 6) == 0){
            int group_id = atoi(message + 6);
            int result = join_group(group_id, c);
            if (result == 2){
                send_line(c->fd, ERR, "Failed to join, this group is full.");
                return 0;
            }
            else if (result == 1){
                send_line(c->fd, ERR, "Failed to join, group does not exist.");
                return 0;
            }
            char *response = format_string("Joined group %s", groups[group_id]->name);
            send_line(c->fd, OK, response);
            free(response);
            return 0;
        }

        // leave group
        if (strncmp(message, "/leave", 6) == 0){
            if (c->group_id == -1){
                send_line(c->fd, ERR, "You are not in a group.");
                return 0;
            }
            leave_group(c);
            send_line(c->fd, OK, "Left group successfully.");
            return 0;
        }

        // create group
        if (strncmp(message, "/creategroup ", 13) == 0){
            // creategroup <group_name> <max_members>
            char *args = message + 13;
            char *group_name = strtok(args, " ");
            char *max_members_str = strtok(NULL, " ");
            if (group_name == NULL || max_members_str == NULL){
                send_line(c->fd, ERR, "Invalid command format. Use /creategroup <group_name> <max_members>");
                return 0;
            }
            int max_members = atoi(max_members_str);
            int result = create_group(group_name, max_members);
            if (result == 1){
                char *response = format_string("Max members cannot exceed %d.", MAX_CLIENTS);
                send_line(c->fd, ERR, response);
                free(response);
                return 0;
            }
            else if (result == 2){
                send_line(c->fd, ERR, "Group name already exists.");
                return 0;
            }
            else if (result == 3){
                send_line(c->fd, ERR, "Too many groups!");
                return 0;
            }
            else if (result == 4){
                send_line(c->fd, ERR, "Group name cannot exceed 20 characters.");
                return 0;
            }
            else{
                send_line(c->fd, OK, "Group created successfully.");
                return 0;
            }
        }

        // list group members
        if (strncmp(message, "/members ", 9) == 0){
            int group_id = atoi(message + 9);
            if (group_id > MAX_GROUPS - 1 || group_id < 0 || groups[group_id] == NULL){
                send_line(c->fd, ERR, "Group does not exist.");
                return 0;
            }
            char *response = get_group_members(group_id);
            send_line(c->fd, MEMBERS, response);
            free(response);
            return 0;
        }

        // only list online users if not in a group, otherwise list group members
        if (strncmp(message, "/here", 5) == 0){
            if (c->group_id != -1){
                char *response = get_group_members(c->group_id);
                send_line(c->fd, MEMBERS, response);
                free(response);
                return 0;
            }
            else{
                char *response = get_client_list();
                send_line(c->fd, HERE, response);
                free(response);
                return 0;
            }
        }

        // unknown command
        send_line(c->fd, ERR, "Unknown command.");
        return 0;
    
    }
    else{
        // name not set yet, this is here so name setup doesn't block main event loop
        if (!c->has_name){
            if (strlen(message) > MAX_USERNAME){
                send_line(c->fd, ERR, "Name cannot exceed 20 characters.");
                return 0;
            }
            if (check_name_exists(message, c)){
                send_line(c->fd, ERR, "Name already taken, please choose another name.");
                return 0;
            }
            strncpy(c->name, message, strlen(message));
            c->name[strlen(message)] = '\0';
            c->has_name = true;
            char *join_msg = format_string("Welcome to the chat server, %s!\nUse /help for a list of commands.", c->name);
            send_line(c->fd, SYS, join_msg);
            free(join_msg);
            return 0;
        }

        // not in group yet
        if (c->group_id == -1){
            send_line(c->fd, ERR, "You are not in a group. Find groups with /listgroups and join a group with /join <group_id>");
            return 0;
        }

        // chat message
        broadcast_message(c->group_id, message, c);
        return 0;
    }
}

// process complete lines in client buffer
void process_complete_lines(client *c){
    int pos;
    while ((pos = find_network_newline(c->buf, c->inbuf)) >= 0){
        char line[MAX_MESSAGE_LENGTH];
        memcpy(line, c->buf, pos - 2);
        line[pos - 2] = '\0';
        
        handle_client(c, line);

        int remaining = c->inbuf - pos;
        memmove(c->buf, c->buf + pos, remaining);
        c->inbuf = remaining;
    }
}

// read client socket into client buffer, like done in lab10
int read_client_buffer(client *c){
    int room = MAX_MESSAGE_LENGTH - c->inbuf;
    if (room <= 0) {
        remove_client(c);
        return -1;
    }
    int n = read(c->fd, c->buf + c->inbuf, room);
    if (n < 0){
        if (errno == EAGAIN || errno == EWOULDBLOCK){
            return 0;
        } else{
            perror("read");
            remove_client(c);
            return -1;
        }
    }
    else if (n == 0){
        printf("Client %s disconnected.\n", c->name);
        remove_client(c);
        return -1;
    }

    c->inbuf += n;

    process_complete_lines(c);
    return 0;
}

client *find_client_by_fd(int fd) {
    for (int i = 0; i < n_clients; i++) {
        if (clients[i]->fd == fd) {
            return clients[i];
        }
    }
    return NULL;
}

// server startup!
int main() {
    // -------------------------------------
    // "normal" shutdown code from internet
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    // -------------------------------------

    int port = PORT;
    int max_clients = MAX_CLIENTS;

    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        perror("socket");
        exit(1);
    }

    int opt = 1;
    setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(port);

    if (bind(listenfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(listenfd, max_clients) < 0) {
        perror("listen");
        exit(1);
    }

    // poll loop with reference to
    // https://github.com/raoulmillais/linux-system-programming/blob/master/src/poll-example.c

    while(running){
        struct pollfd pfds[MAX_CLIENTS + 1];
        int nfds = 1;

        pfds[0].fd = listenfd;
        pfds[0].events = POLLIN;
        pfds[0].revents = 0;

        for (int i = 0; i < n_clients; i++) {
            pfds[nfds].fd = clients[i]->fd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }

        int ready = poll(pfds, nfds, -1);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            exit(1);
        }

        if (pfds[0].revents & POLLIN) {
            int ncfd = accept(listenfd, NULL, NULL);
            if (ncfd < 0) {
                perror("accept");
            } else {
                printf("New client connected: fd %d\n", ncfd);

                if (n_clients >= max_clients) {
                    fprintf(stderr, "Max clients reached, rejecting connection\n");
                    close(ncfd);
                } else {
                    char *welcome_msg = "Welcome, please enter your name:";
                    send_line(ncfd, SYS, welcome_msg);
                    add_client(ncfd);
                }
            }
        }

        for (int i = 1; i < nfds; i++) {
            if (pfds[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                client *c = find_client_by_fd(pfds[i].fd);
                if (c != NULL) {
                    read_client_buffer(c);
                }
            }
        }
    }

    // cleanup
    deallocate_all();
    close(listenfd);

    return 0;
}