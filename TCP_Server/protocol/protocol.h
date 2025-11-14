#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "../user/user.h"

/**
 * @brief Process a single command line
 * @param command_line The command line to process (null-terminated, no \n)
 * @param sockfd Socket file descriptor
 * @param users Array of User accounts
 * @param user_count Number of users
 */
void process_single_command(const char *command_line, int sockfd,
                            User users[], int user_count);

#endif