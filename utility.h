#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>


void recv_msg(int sd, char *msg);
void send_msg(int sd, char *msg);
void lista_comandi_client();
