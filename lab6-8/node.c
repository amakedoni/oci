#include <nats/nats.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>

typedef struct {
    char *key;
    int value;
} Item;

Item *dict = NULL;
int count = 0;

char *execute(int id, const char *data) {
    char *command = strdup(data);
    char *answer = malloc(strlen(data) + 64);
    char *key = strtok(command, " \t\r\n");
    char *value = strtok(NULL, " \t\r\n");
    if (!key ||
        strspn(key, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789") != strlen(key) ||
        strtok(NULL, " \t\r\n")) {
        sprintf(answer, "Error:%d: Invalid command", id);
        free(command);
        return answer;
    }
    int i = 0;
    while (i < count && strcmp(dict[i].key, key))
        i++;
    if (value) {
        char *end;
        errno = 0;
        long number = strtol(value, &end, 10);

        if (errno == ERANGE || end == value || *end != '\0' ||
            number < INT_MIN || number > INT_MAX) {
            sprintf(answer, "Error:%d: Invalid value", id);
            free(command);
            return answer;
        }
        if (i == count) {
            dict = realloc(dict, (count + 1) * sizeof(Item));
            dict[i].key = strdup(key);
            count++;
        }
        dict[i].value = (int)number;
        sprintf(answer, "Ok:%d", id);
    } else if (i < count) {
        sprintf(answer, "Ok:%d: %d", id, dict[i].value);
    } else {
        sprintf(answer, "Ok:%d: '%s' not found", id, key);
    }
    free(command);
    return answer;
}

void worker(natsConnection *conn, natsSubscription *sub,
            natsMsg *msg, void *arg) {
    const char *subject = natsMsg_GetSubject(msg);
    const char *next = strchr(subject, '.') + 1;
    const char *data = natsMsg_GetData(msg);
    const char *reply = natsMsg_GetReply(msg);
    char *answer = NULL;
    if (!data) data = "";

    if (*next == 'X') {
        if (strcmp(data, "!")) {
            answer = execute(*(int *)arg, data);
            data = answer;
        }
        next += 2;
    }

    if (*next == 'R')
        natsConnection_PublishString(conn, reply, data);
    else
        natsConnection_PublishRequestString(conn, next, reply, data);
    free(answer);
    natsMsg_Destroy(msg);
}

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    int id = atoi(argv[1]);
    natsConnection *conn = NULL;
    natsSubscription *sub = NULL;
    char subject[32];
    sprintf(subject, "%d.>", getpid());
    if (natsConnection_ConnectTo(&conn, "nats://127.0.0.1:4222") != NATS_OK)
        return 1;
    if (natsConnection_Subscribe(&sub, conn, subject, worker, &id) != NATS_OK)
        return 1;
    while (1)
        pause();
}
