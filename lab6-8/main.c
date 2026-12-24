#include <nats/nats.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <stdatomic.h>

#define TIMEOUT 2000

typedef struct {
    int id;
    int pid;
    int parent;
} Node;

Node *nodes = NULL;
int count = 0;
int number = 0;
atomic_int pending = 0;
natsConnection *conn = NULL;

int find(int id) {
    for (int i = 0; i < count; i++)
        if (nodes[i].pid && nodes[i].id == id)
            return i;
    return -1;
}

void add_pid(char *subject, int pid) {
    char part[20];
    sprintf(part, "%d.", pid);
    strcat(subject, part);
}

int route(int i, char *subject) {
    int path[count];
    int length = 0;
    while (i != -1) {
        if (nodes[i].pid <= 0) return 0;
        path[length] = nodes[i].pid;
        length++;
        i = nodes[i].parent;
    }
    subject[0] = '\0';
    for (int j = length - 1; j >= 0; j--)
        add_pid(subject, path[j]);
    strcat(subject, "X.");
    for (int j = 1; j < length; j++)
        add_pid(subject, path[j]);
    strcat(subject, "R");
    return 1;
}

int ping(int i, int timeout) {
    char subject[32 * count + 32];
    if (!route(i, subject)) return 0;
    natsMsg *reply = NULL;
    natsStatus status = natsConnection_RequestString(
        &reply, conn, subject, "!", timeout);
    if (reply) natsMsg_Destroy(reply);
    return status == NATS_OK;
}

void result(natsConnection *conn, natsSubscription *sub,
            natsMsg *msg, void *arg) {
    int id = *(int *)arg;
    if (!msg || natsMsg_IsNoResponders(msg))
        printf("Error:%d: Node is unavailable\n", id);
    else
        puts(natsMsg_GetData(msg));
    if (msg) natsMsg_Destroy(msg);
    natsSubscription_Destroy(sub);
    pending--;
}

void exec(int i, char *command) {
    char subject[32 * count + 32];
    if (!route(i, subject)) {
        printf("Error:%d: Node is unavailable\n", nodes[i].id);
        return;
    }

    char reply[32];
    number++;
    sprintf(reply, "%d.%d", getpid(), number);
    natsSubscription *sub = NULL;
    pending++;
    natsStatus status = natsConnection_SubscribeTimeout(
        &sub, conn, reply, TIMEOUT, result, &nodes[i].id);
    if (status == NATS_OK) {
        natsConnection_PublishRequestString(conn, subject, reply, command);
    } else {
        printf("Error:%d: Node is unavailable\n", nodes[i].id);
        pending--;
    }
}

void stop(int i) {
    if (nodes[i].pid > 0) {
        kill(nodes[i].pid, SIGKILL);
        waitpid(nodes[i].pid, NULL, 0);
    }
    nodes[i].pid = 0;
}

const char *create(int id, int parent) {
    if (find(id) != -1) return "Error: Already exists";
    if (id == -1) return "Error: Invalid id";
    int p = find(parent);
    if (parent != -1 && p == -1) return "Error: Parent not found";
    while (pending) nats_Sleep(10);
    if (p != -1 && !ping(p, TIMEOUT))
        return "Error: Parent is unavailable";

    char name[20];
    sprintf(name, "%d", id);
    int pid = fork();
    if (pid == 0) {
        execl("./node", "node", name, NULL);
        _exit(1);
    }
    if (pid < 0) return "Error: Cannot create process";

    nodes = realloc(nodes, (count + 1) * sizeof(Node));
    int i = count;
    nodes[i] = (Node){id, pid, p};
    count++;

    int64_t end = nats_Now() + TIMEOUT;
    while (!ping(i, 100)) {
        if (nats_Now() >= end) {
            stop(i);
            return "Error: Cannot connect";
        }
        nats_Sleep(10);
    }
    if (p != -1)
        for (int j = 0; j < i; j++)
            if (nodes[j].pid && nodes[j].parent == p)
                nodes[j].parent = i;
    printf("Ok: %d\n", pid);
    return NULL;
}

const char *remove_node(int i) {
    while (pending) nats_Sleep(10);
    if (!ping(i, TIMEOUT)) return "Error: Node is unavailable";
    for (int j = 0; j < count; j++)
        if (nodes[j].pid && nodes[j].parent == i)
            nodes[j].parent = nodes[i].parent;
    stop(i);
    return "Ok";
}

int main(void) {
    if (natsConnection_ConnectTo(&conn, "nats://127.0.0.1:4222") != NATS_OK) {
        puts("Error: Cannot connect to NATS");
        return 1;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    char *line = NULL;
    size_t size = 0;
    while (getline(&line, &size, stdin) != -1) {
        for (int i = 0; i < count; i++)
            if (nodes[i].pid > 0 &&
                waitpid(nodes[i].pid, NULL, WNOHANG) == nodes[i].pid)
                nodes[i].pid = -nodes[i].pid;
        char command[16];
        int id, parent = -1, pos = 0;
        if (sscanf(line, "%15s %d%n", command, &id, &pos) != 2)
            continue;
        int i = find(id);
        if (!strcmp(command, "create")) {
            sscanf(line + pos, "%d", &parent);
            const char *error = create(id, parent);
            if (error) puts(error);
        } else if (!strcmp(command, "exec")) {
            if (i == -1) printf("Error:%d: Not found\n", id);
            else exec(i, line + pos);
        } else if (i == -1) {
            puts("Error: Not found");
        } else if (!strcmp(command, "ping")) {
            printf("Ok: %d\n", ping(i, TIMEOUT));
        } else if (!strcmp(command, "remove")) {
            puts(remove_node(i));
        }
    }
    while (pending) nats_Sleep(10);
    for (int i = 0; i < count; i++)
        if (nodes[i].pid) stop(i);
    free(line);
    free(nodes);
    natsConnection_Destroy(conn);
    nats_Close();
}
