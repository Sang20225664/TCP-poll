#ifndef AUTH_H
#define AUTH_H

#include "../user/user.h"

// Simplified signatures - session management is internal
int processUSER(char *username, User users[], int user_count, int sockfd);
int processPOST(char *content, int sockfd, User users[], int user_count);
int processBYE(int sockfd);

#endif