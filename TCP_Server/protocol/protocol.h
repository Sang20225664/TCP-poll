#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "../user/user.h"

void process_single_command(const char *command_line, int sockfd,
                            User users[], int user_count);

#endif