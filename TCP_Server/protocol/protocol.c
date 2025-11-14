#include "protocol.h"
#include "../user/user.h"
#include "../auth/auth.h"
#include "../session/session.h"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

/**
 * @brief Process a single command line
 * @param command_line The command line to process (null-terminated, no \n)
 * @param sockfd Socket file descriptor
 * @param users Array of User accounts
 * @param user_count Number of users
 */
void process_single_command(const char *command_line, int sockfd,
                            User users[], int user_count)
{
    char cmd[10] = {0};
    char arg[512] = {0};
    char res[128];

    // Safe parsing
    sscanf(command_line, "%9s %511[^\n]", cmd, arg);

    printf("[Client %d Command] %s\n", sockfd, command_line);

    if (strcmp(cmd, "USER") == 0)
    {
        int code = processUSER(arg, users, user_count, sockfd);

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
        int code = processPOST(arg, sockfd, users, user_count);

        if (code == 120)
            sprintf(res, "120 Post message successful\n");
        else if (code == 221)
            sprintf(res, "221 You must login first\n");
        else
            sprintf(res, "300 Undefined command\n");

        send(sockfd, res, strlen(res), 0);
    }
    else if (strcmp(cmd, "BYE") == 0)
    {
        int code = processBYE(sockfd);

        if (code == 130)
            sprintf(res, "130 Logout successful\n");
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
}