#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <sys/poll.h>
#include <limits.h> // For OPEN_MAX

#include "protocol/protocol.h"
#include "user/user.h"
#include "auth/auth.h"
#include "session/session.h"

#define BACKLOG 20
#define OPEN_MAX 1024  // Define OPEN_MAX for maximum number of clients
#define BUFF_SIZE 4096 // Define BUFF_SIZE for buffer size
#define INFTIM -1      // Define INFTIM for infinite timeout

User users[MAX_USERS];
int user_count = 0;

// Client state for each connection
typedef struct
{
    char buffer[BUFF_SIZE];
    int buffer_len;
    int logged_in;
    int current_user_index;
} ClientState;

ClientState client_states[OPEN_MAX];

/**
 * @brief TCP Server Application
 * - description
 *   This is the main function for the TCP server application. It initializes
 *   the server, loads user accounts, and listens for incoming client connections.
 *   For each client connection, it spawns a new process to handle communication.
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

    // Load user accounts once
    user_count = loadAccounts("TCP_Server/account.txt", users, MAX_USERS);
    if (user_count == 0)
    {
        printf("Warning: No accounts loaded. Check account.txt file.\n");
    }

    // Initialize sessions
    init_sessions();

    int listen_sock, conn_sock;
    struct sockaddr_in server_addr, client_addr;
    int nready;

    // Create socket
    if ((listen_sock = socket(AF_INET, SOCK_STREAM, 0)) == -1)
    {
        perror("socket() error");
        exit(EXIT_FAILURE);
    }

    // Set socket options to reuse address
    int opt = 1;
    if (setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt() error");
    }

    memset(&server_addr, 0, sizeof(server_addr));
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

    // Initialize client array
    struct pollfd client[OPEN_MAX];
    client[0].fd = listen_sock;
    client[0].events = POLLIN;
    for (int i = 1; i < OPEN_MAX; i++)
    {
        client[i].fd = -1; // -1 indicates available entry
    }
    int maxi = 0; // Max index into client[] array

    // Initialize client states
    memset(client_states, 0, sizeof(client_states));

    // Replace the main loop with poll logic
    while (1)
    {
        nready = poll(client, maxi + 1, INFTIM);
        if (nready < 0)
        {
            perror("poll() error");
            break;
        }

        if (client[0].revents & POLLIN) // New client connection
        {
            socklen_t addrlen = sizeof(client_addr);
            conn_sock = accept(listen_sock, (struct sockaddr *)&client_addr, &addrlen);
            if (conn_sock < 0)
            {
                perror("accept() error");
                continue;
            }
            add_session(conn_sock, client_addr);
            send(conn_sock, "100 Welcome to server\n", 23, 0);
            printf("[Server] New connection from %s:%d (sockfd=%d)\n",
                   inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), conn_sock);

            for (int i = 1; i < OPEN_MAX; i++)
            {
                if (client[i].fd < 0)
                {
                    client[i].fd = conn_sock; // Save descriptor
                    client[i].events = POLLIN;
                    if (i > maxi)
                        maxi = i; // Update max index
                    break;
                }
            }

            if (--nready <= 0)
                continue; // No more readable descriptors
        }

        for (int i = 1; i <= maxi; i++)
        {
            int sockfd = client[i].fd;
            if (sockfd < 0)
                continue;

            if (client[i].revents & (POLLIN | POLLERR))
            {
                char buf[BUFF_SIZE];
                int n = recv(sockfd, buf, sizeof(buf) - 1, 0);
                if (n <= 0)
                {
                    // Connection closed or error
                    printf("[Server] Client disconnected: sockfd=%d\n", sockfd);
                    close(sockfd);
                    client[i].fd = -1;
                    remove_session(sockfd);
                }
                else
                {
                    // Append to buffer
                    buf[n] = '\0';
                    int space_left = BUFF_SIZE - client_states[i].buffer_len - 1;
                    if (n < space_left)
                    {
                        memcpy(client_states[i].buffer + client_states[i].buffer_len, buf, n);
                        client_states[i].buffer_len += n;
                        client_states[i].buffer[client_states[i].buffer_len] = '\0';
                    }

                    // Process complete commands (lines ending with \n)
                    char *newline;
                    while ((newline = strchr(client_states[i].buffer, '\n')) != NULL)
                    {
                        *newline = '\0';

                        // Remove \r if present
                        int cmd_len = strlen(client_states[i].buffer);
                        if (cmd_len > 0 && client_states[i].buffer[cmd_len - 1] == '\r')
                        {
                            client_states[i].buffer[cmd_len - 1] = '\0';
                        }

                        printf("[Client %d] Command: %s\n", sockfd, client_states[i].buffer);

                        // Parse and process command
                        char cmd[10] = {0};
                        char arg[512] = {0};
                        char res[128];

                        sscanf(client_states[i].buffer, "%9s %511[^\n]", cmd, arg);

                        if (strcmp(cmd, "USER") == 0)
                        {
                            int code = processUSER(arg, &client_states[i].logged_in,
                                                   &client_states[i].current_user_index,
                                                   users, user_count,
                                                   sockfd, get_sessions(), MAX_SESSIONS, NULL);

                            if (code == 110)
                                sprintf(res, "110 Login successful\n");
                            else if (code == 211)
                                sprintf(res, "211 Account is blocked\n");
                            else if (code == 212)
                                sprintf(res, "212 Account does not exist\n");
                            else if (code == 213)
                                sprintf(res, "213 Already logged in\n");
                            else
                                sprintf(res, "300 Undefined command\n");

                            send(sockfd, res, strlen(res), 0);
                        }
                        else if (strcmp(cmd, "POST") == 0)
                        {
                            int code = processPOST(arg, client_states[i].logged_in);

                            if (code == 120)
                            {
                                sprintf(res, "120 Post message successful\n");
                                if (client_states[i].current_user_index >= 0)
                                {
                                    printf("[POST] User '%s' posted: %s\n",
                                           users[client_states[i].current_user_index].name, arg);
                                }
                            }
                            else if (code == 221)
                                sprintf(res, "221 You must login first\n");
                            else
                                sprintf(res, "300 Undefined command\n");

                            send(sockfd, res, strlen(res), 0);
                        }
                        else if (strcmp(cmd, "BYE") == 0)
                        {
                            int code = processBYE(&client_states[i].logged_in, sockfd,
                                                  get_sessions(), MAX_SESSIONS, NULL);

                            if (code == 130)
                            {
                                sprintf(res, "130 Logout successful\n");
                                client_states[i].current_user_index = -1;
                            }
                            else if (code == 221)
                                sprintf(res, "221 You must login first\n");
                            else
                                sprintf(res, "300 Undefined command\n");

                            send(sockfd, res, strlen(res), 0);
                        }
                        else
                        {
                            sprintf(res, "300 Undefined command\n");
                            send(sockfd, res, strlen(res), 0);
                        }

                        // Shift buffer
                        int consumed = (newline - client_states[i].buffer) + 1;
                        memmove(client_states[i].buffer, client_states[i].buffer + consumed,
                                client_states[i].buffer_len - consumed);
                        client_states[i].buffer_len -= consumed;
                        client_states[i].buffer[client_states[i].buffer_len] = '\0';
                    }
                }

                if (--nready <= 0)
                    break;
            }
        }
    }

    close(listen_sock);
    return 0;
}