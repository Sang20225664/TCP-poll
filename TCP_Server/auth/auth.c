#include "../user/user.h"
#include "../session/session.h"
#include "auth.h"
#include <string.h>
#include <stdio.h>

/**
 * @brief Process USER command with session management
 * @return response code
 */
int processUSER(char *username, User users[], int user_count, int sockfd)
{
    if (username == NULL || strlen(username) == 0)
        return 300; // wrong format

    printf("USER: username='%s', sockfd=%d\n", username, sockfd);

    // Get current session
    int session_idx = find_session_by_sockfd(sockfd);
    if (session_idx == -1)
    {
        printf("ERROR: Session not found for sockfd=%d\n", sockfd);
        return 300;
    }

    Session *sessions = get_sessions();

    // Check if already logged in on this session
    if (sessions[session_idx].logged_in)
    {
        printf("User already logged in on this session\n");
        return 213; // already logged in
    }

    // Find user in database
    int idx = findUser(username, users, user_count);

    if (idx == -1)
    {
        printf("User '%s' not found\n", username);
        return 212; // user not exist
    }

    if (users[idx].status == 0)
    {
        printf("User '%s' is blocked\n", username);
        return 211; // user blocked
    }

    // Update session with login info
    update_session_login(sockfd, username, 1);
    printf("USER: Login successful for '%s'\n", username);

    return 110; // login success
}

/**
 * @brief Process POST command
 */
int processPOST(char *content, int sockfd, User users[], int user_count)
{
    int session_idx = find_session_by_sockfd(sockfd);
    if (session_idx == -1)
        return 300;

    Session *sessions = get_sessions();

    if (!sessions[session_idx].logged_in)
        return 221; // not logged in

    // Log the post with username
    if (strlen(sessions[session_idx].username) > 0)
    {
        int user_idx = findUser(sessions[session_idx].username, users, user_count);
        if (user_idx >= 0)
        {
            printf("[POST] User '%s' posted: %s\n",
                   users[user_idx].name, content);
        }
    }

    return 120; // post successful
}

/**
 * @brief Process BYE command - logout user
 */
int processBYE(int sockfd)
{
    int session_idx = find_session_by_sockfd(sockfd);
    if (session_idx == -1)
        return 300;

    Session *sessions = get_sessions();

    if (!sessions[session_idx].logged_in)
        return 221; // not logged in

    printf("BYE: sockfd=%d, user='%s'\n", sockfd, sessions[session_idx].username);

    // Clear login status
    update_session_login(sockfd, NULL, 0);

    return 130; // logout successful
}