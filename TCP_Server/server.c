#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/poll.h>

#include "protocol/protocol.h"
#include "user/user.h"
#include "session/session.h"

#define BACKLOG 20
#define OPEN_MAX 1024
#define BUFF_SIZE 4096
#define INFTIM -1

User users[MAX_USERS];
int user_count = 0;

// Client buffer for incomplete commands
typedef struct
{
    char buffer[BUFF_SIZE];
    int buffer_len;
} ClientBuffer;

ClientBuffer client_buffers[OPEN_MAX];

/**
 * @brief Handle new client connection
 */
void handle_new_connection(int listen_sock, struct pollfd client[], int *maxi)
{
    struct sockaddr_in client_addr;
    socklen_t addrlen = sizeof(client_addr);

    int conn_sock = accept(listen_sock, (struct sockaddr *)&client_addr, &addrlen);
    if (conn_sock < 0)
    {
        perror("accept() error");
        return;
    }

    add_session(conn_sock, client_addr);
    send(conn_sock, "100 Welcome to server\n", 23, 0);
    printf("[Server] New connection from %s:%d (sockfd=%d)\n",
           inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), conn_sock);

    // Find empty slot
    for (int i = 1; i < OPEN_MAX; i++)
    {
        if (client[i].fd < 0)
        {
            client[i].fd = conn_sock;
            client[i].events = POLLIN;
            if (i > *maxi)
                *maxi = i;
            break;
        }
    }
}

/**
 * @brief Process client data with stream handling
 */
void handle_client_data(int sockfd, ClientBuffer *cb, struct pollfd client[], int index)
{
    char buf[BUFF_SIZE];
    int n = recv(sockfd, buf, sizeof(buf) - 1, 0);

    if (n <= 0)
    {
        printf("[Server] Client disconnected: sockfd=%d\n", sockfd);
        close(sockfd);
        client[index].fd = -1;
        remove_session(sockfd);
        cb->buffer_len = 0;
        return;
    }

    buf[n] = '\0';

    // Append to client's buffer
    int space_left = BUFF_SIZE - cb->buffer_len - 1;
    if (n >= space_left)
    {
        printf("[Server] Buffer overflow for client %d\n", sockfd);
        cb->buffer_len = 0;
        return;
    }

    memcpy(cb->buffer + cb->buffer_len, buf, n);
    cb->buffer_len += n;
    cb->buffer[cb->buffer_len] = '\0';

    // Process all complete commands (lines ending with \n)
    char *newline;
    while ((newline = strchr(cb->buffer, '\n')) != NULL)
    {
        *newline = '\0';

        // Remove \r if present
        int cmd_len = strlen(cb->buffer);
        if (cmd_len > 0 && cb->buffer[cmd_len - 1] == '\r')
        {
            cb->buffer[cmd_len - 1] = '\0';
        }

        // Process the command
        if (strlen(cb->buffer) > 0)
        {
            process_single_command(cb->buffer, sockfd, users, user_count);
        }

        // Shift remaining buffer forward
        int consumed = (newline - cb->buffer) + 1;
        memmove(cb->buffer, cb->buffer + consumed, cb->buffer_len - consumed);
        cb->buffer_len -= consumed;
        cb->buffer[cb->buffer_len] = '\0';
    }
}

/**
 * @brief TCP Server Application
 */
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: %s <Server_Port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int PORT = atoi(argv[1]);
    if (PORT <= 0)
    {
        printf("Invalid port number.\n");
        exit(EXIT_FAILURE);
    }

    // Load user accounts
    user_count = loadAccounts("TCP_Server/account.txt", users, MAX_USERS);
    if (user_count == 0)
    {
        printf("Warning: No accounts loaded. Check account.txt file.\n");
    }

    // Initialize sessions
    init_sessions();

    // Create socket
    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock == -1)
    {
        perror("socket() error");
        exit(EXIT_FAILURE);
    }

    // Set socket options
    int opt = 1;
    if (setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt() error");
    }

    // Bind
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(listen_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
    {
        perror("bind() error");
        exit(EXIT_FAILURE);
    }

    if (listen(listen_sock, BACKLOG) == -1)
    {
        perror("listen() error");
        exit(EXIT_FAILURE);
    }

    printf("Server started at port %d...\n", PORT);
    printf("Waiting for connections...\n");

    // Initialize poll array
    struct pollfd client[OPEN_MAX];
    client[0].fd = listen_sock;
    client[0].events = POLLIN;

    for (int i = 1; i < OPEN_MAX; i++)
        client[i].fd = -1;

    int maxi = 0;
    memset(client_buffers, 0, sizeof(client_buffers));

    // Main server loop
    while (1)
    {
        int nready = poll(client, maxi + 1, INFTIM);
        if (nready < 0)
        {
            perror("poll() error");
            break;
        }

        // Check for new connections
        if (client[0].revents & POLLIN)
        {
            handle_new_connection(listen_sock, client, &maxi);
            if (--nready <= 0)
                continue;
        }

        // Check existing clients
        for (int i = 1; i <= maxi; i++)
        {
            int sockfd = client[i].fd;
            if (sockfd < 0)
                continue;

            if (client[i].revents & (POLLIN | POLLERR))
            {
                handle_client_data(sockfd, &client_buffers[i], client, i);
                if (--nready <= 0)
                    break;
            }
        }
    }

    close(listen_sock);
    return 0;
}