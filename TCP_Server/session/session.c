#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "session.h"

#define MAX_NAME 512 // Match with user.h

// Global sessions array
static Session sessions[MAX_SESSIONS];

/**
 * @brief Initialize sessions array
 */
void init_sessions(void)
{
    memset(sessions, 0, sizeof(sessions));
}

/**
 * @brief Get sessions array pointer
 */
Session *get_sessions(void)
{
    return sessions;
}

/**
 * @brief Find session index by socket descriptor
 * @return Session index if found, -1 otherwise
 */
int find_session_by_sockfd(int sockfd)
{
    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (sessions[i].active && sessions[i].sockfd == sockfd)
        {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Check if username is already logged in on another client
 * @return Session index if found, -1 otherwise
 */
int find_logged_username(const char *username, int exclude_sockfd)
{
    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (sessions[i].active &&
            sessions[i].logged_in &&
            sessions[i].sockfd != exclude_sockfd &&
            strcmp(sessions[i].username, username) == 0)
        {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Add a new session
 * @return Session index if added successfully, -1 if full
 */
int add_session(int sockfd, struct sockaddr_in addr)
{
    int slot = -1;
    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (!sessions[i].active)
        {
            slot = i;
            sessions[i].sockfd = sockfd;
            sessions[i].addr = addr;
            sessions[i].active = 1;
            sessions[i].logged_in = 0;
            memset(sessions[i].username, 0, MAX_NAME);
            break;
        }
    }
    return slot;
}

/**
 * @brief Remove session
 * @param sockfd Socket file descriptor
 */
void remove_session(int sockfd)
{
    int idx = find_session_by_sockfd(sockfd);
    if (idx != -1)
    {
        sessions[idx].active = 0;
        sessions[idx].logged_in = 0;
        sessions[idx].username[0] = '\0';
        printf("[Session] Removed session for socket %d\n", sockfd);
    }
}

/**
 * @brief Update session login status
 * @param sockfd Socket file descriptor
 * @param username Username (can be NULL)
 * @param logged_in Login status (1 = logged in, 0 = logged out)
 */
void update_session_login(int sockfd, const char *username, int logged_in)
{
    int idx = find_session_by_sockfd(sockfd);
    if (idx != -1)
    {
        sessions[idx].logged_in = logged_in;
        if (logged_in && username)
        {
            strncpy(sessions[idx].username, username, MAX_NAME - 1);
            sessions[idx].username[MAX_NAME - 1] = '\0';
        }
        else
        {
            sessions[idx].username[0] = '\0';
        }
    }
}
