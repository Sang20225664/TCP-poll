#ifndef SESSION_H
#define SESSION_H

#include <netinet/in.h>

#define MAX_SESSIONS 100

// Forward declaration (Session is defined in auth.h)
typedef struct Session Session;

// Session structure definition
struct Session
{
    int sockfd;
    struct sockaddr_in addr;
    int active;
    int logged_in;
    char username[512]; // Match MAX_NAME from user.h
};

/**
 * @brief Find session index by socket descriptor
 * @param sockfd Socket file descriptor
 * @return Session index if found, -1 otherwise
 */
int find_session_by_sockfd(int sockfd);

/**
 * @brief Check if username is already logged in on another client
 * @param username Username to check
 * @param exclude_sockfd Socket to exclude from search
 * @return Session index if found, -1 otherwise
 */
int find_logged_username(const char *username, int exclude_sockfd);

/**
 * @brief Add a new session
 * @param sockfd Socket file descriptor
 * @param addr Client address
 * @return Session index if added successfully, -1 if full
 */
int add_session(int sockfd, struct sockaddr_in addr);

/**
 * @brief Remove session by socket descriptor
 * @param sockfd Socket file descriptor
 */
void remove_session(int sockfd);

/**
 * @brief Update session login status
 * @param sockfd Socket file descriptor
 * @param username Username (can be NULL)
 * @param logged_in Login status (1 = logged in, 0 = logged out)
 */
void update_session_login(int sockfd, const char *username, int logged_in);

/**
 * @brief Initialize sessions array
 */
void init_sessions(void);

/**
 * @brief Get sessions array pointer
 * @return Pointer to sessions array
 */
Session *get_sessions(void);

#endif
