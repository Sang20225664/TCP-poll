#include "../user/user.h"
#include "auth.h"
#include <string.h>
#include <stdio.h>

/**
 * @brief Process USER command with session management
 * @return response code
 */
int processUSER(char *username, int *logged_in, int *current_index,
                User users[], int user_count,
                int sockfd, Session *sessions, int max_sessions,
                void *session_mutex)
{
    (void)session_mutex; // Not used in single-threaded version

    if (username == NULL || strlen(username) == 0)
        return 300; // wrong format

    printf("USER: username='%s', sockfd=%d, logged_in=%d\n", username, sockfd, *logged_in);

    // Check if already logged in on this session
    if (*logged_in)
    {
        printf(" User already logged in on this session\n");
        return 213; // already logged in
    }

    int idx = findUser(username, users, user_count);

    if (idx == -1)
    {
        printf(" User '%s' not found\n", username);
        return 212; // user not exist
    }

    if (users[idx].status == 0)
    {
        printf("User '%s' is blocked\n", username);
        return 211; // user blocked
    }

    *logged_in = 1;
    *current_index = idx;

    // Update session
    for (int i = 0; i < max_sessions; i++)
    {
        if (sessions[i].active && sessions[i].sockfd == sockfd)
        {
            strncpy(sessions[i].username, username, MAX_NAME - 1);
            sessions[i].username[MAX_NAME - 1] = '\0';
            sessions[i].logged_in = 1;
            printf("Session[%d] updated: username='%s', logged_in=1\n", i, username);
            break;
        }
    }

    printf("USER: Login successful for '%s'\n", username);
    return 110; // login success
}

/**
 * @brief Process POST command
 */
int processPOST(char *content, int logged_in)
{
    (void)content; // Suppress unused parameter warning

    if (!logged_in)
        return 221; // not logged in

    return 120; // post successful
}

/**
 * @brief Process BYE command - now with session cleanup
 */
int processBYE(int *logged_in, int sockfd, Session *sessions, int max_sessions, void *session_mutex)
{
    (void)session_mutex; // Not used in single-threaded version

    if (!*logged_in)
        return 221; // not logged in

    printf("BYE: sockfd=%d\n", sockfd);

    *logged_in = 0;

    for (int i = 0; i < max_sessions; i++)
    {
        if (sessions[i].active && sessions[i].sockfd == sockfd)
        {
            printf("Clearing session[%d]: username='%s'\n", i, sessions[i].username);
            memset(sessions[i].username, 0, MAX_NAME);
            sessions[i].logged_in = 0;
            break;
        }
    }

    return 130; // logout successful
}