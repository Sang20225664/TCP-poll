#ifndef AUTH_H
#define AUTH_H

#include "../user/user.h"
#include "../session/session.h"
#include <netinet/in.h>
#include <sys/socket.h>

int processUSER(char *username, int *logged_in, int *current_index,
                User users[], int user_count,
                int sockfd, Session *sessions, int max_sessions,
                void *session_mutex);

int processPOST(char *content, int logged_in);

int processBYE(int *logged_in, int sockfd, Session *sessions, int max_sessions, void *session_mutex);

#endif