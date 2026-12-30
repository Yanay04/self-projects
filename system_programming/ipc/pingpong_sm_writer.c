/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h>      /* perror */
#include <sys/types.h>  /* key_t */
#include <sys/ipc.h>    /* ftok, IPC_CREAT */
#include <sys/shm.h>    /* shmget, shmat, shmdt */
#include <string.h>     /* strcpy */

#define FAIL (1)

int main()
{
    key_t key;
    int shmid;
    char* shm_ptr = NULL;

    key = ftok(".", 22);
    if (-1 == key) 
    {
        perror("key creation");
        return (FAIL);
    }

    shmid = shmget(key, 64, IPC_CREAT |0666);
    if (-1 == shmid) 
    {
        perror("shmget");
        return (FAIL);
    }
    
    shm_ptr = (char*)shmat(shmid, NULL, 0);
    if ((void*)-1 == shm_ptr)
    {
        perror("shmat");
        return (FAIL);
    }

    strcpy(shm_ptr, "HELLO FROM P1"); 

    if (-1 == shmdt(shm_ptr))
    {
        perror("shmdt");
        return (FAIL);
    }

    return (0);
}