/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h>      /* perror, printf */
#include <sys/types.h>  /* key_t */
#include <sys/ipc.h>    /* ftok */
#include <sys/shm.h>    /* shmget, shmat, shmdt, SHM_RDONLY */
#include <unistd.h>     /* getpid */

#define FAIL (1)

int main()
{
    key_t key = 0;
    int shmid = 0;
    char* shmPtr = NULL;

    key = ftok(".", 22);
    if (-1 == key) 
    {
        perror("key creation");
        return (FAIL);
    }

    shmid = shmget(key, 0, 0);
    if (-1 == shmid) 
    {
        perror("shmget");
        return (FAIL);
    }

    shmPtr = (char*)shmat(shmid, NULL, SHM_RDONLY);
    if ((void*)-1 == shmPtr)
    {
        perror("shmat");
        return (FAIL);
    }

    printf("pid %d read: %s\n", (int)getpid(), shmPtr);

    if (-1 == shmdt(shmPtr))
    {
        perror("shmdt");
        return (FAIL);
    }

    return (0);
}