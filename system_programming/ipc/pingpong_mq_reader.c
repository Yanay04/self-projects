/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h>      /* perror, printf */
#include <unistd.h>     /* sleep */
#include <sys/types.h>  /* key_t */
#include <sys/ipc.h>    /* ftok, IPC_NOWAIT */
#include <sys/msg.h>    /* msgget, msgrcv */
#include <errno.h>      /* errno, ENOMSG */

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

    key = ftok(".", 22);
    if (-1 == key) 
    {
        perror("key creation");
        return (FAIL);
    }

    msgid = msgget(key, 0);
    if (-1 == msgid) 
    {
        perror("msgget");
        return (FAIL);
    }
    
    while (1) 
    {

        if (-1 == msgrcv(msgid, &message, sizeof(message.msg_txt), 1, IPC_NOWAIT))
        {
            if (ENOMSG == errno) 
            {
                break;
            }
            perror("msgrcv");
            return (FAIL);
        }
        printf("MESSAGE:%s\n", message.msg_txt);
        sleep(1);
    }

    return (0);
}