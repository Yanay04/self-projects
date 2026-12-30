/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h>      /* perror */
#include <string.h>     /* strcpy */
#include <sys/types.h>  /* key_t */
#include <sys/ipc.h>    /* ftok, IPC_CREAT */
#include <sys/msg.h>    /* msgget, msgsnd */

#define FAIL (1)

struct msg_buff
{
    long msg_type;
    char msg_txt[64];

}message;

int main()
{
    key_t key = 0;
    int msgid = 0;
    size_t i = 0;

    key = ftok(".", 22);
    if (-1 == key) 
    {
        perror("key creation");
        return (FAIL);
    }

    msgid = msgget(key, IPC_CREAT | 0666);
    if (-1 == msgid) 
    {
        perror("msgget");
        return (FAIL);
    }
    message.msg_type = 1;
    strcpy(message.msg_txt, "HELLO FROM P1");

    for (i = 0; i < 10; ++i) 
    {
        if (-1 == msgsnd(msgid, &message, sizeof(message.msg_txt), 0))
        {
            perror("msgsnd");
            return (FAIL);
        }
    }

    return (0);
}