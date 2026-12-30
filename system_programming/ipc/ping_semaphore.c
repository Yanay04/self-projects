/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h> /* perror, puts */
#include <unistd.h> /* sleep */
#include <semaphore.h> /* sem_t, sem_open, sem_wait, sem_post, sem_close, sem_unlink, SEM_FAILED */
#include <fcntl.h> /* O_CREAT */

#define SUCCESS (0)
#define FAIL (1)

#define PING_SEM "/ping_sem"
#define PONG_SEM "/pong_sem"

int main()
{
    sem_t* pingsem = NULL;
    sem_t* pongsem = NULL;
    int i = 0;

    pingsem = sem_open(PING_SEM, O_CREAT, 0666, 1);
    if (SEM_FAILED == pingsem) 
    {
        perror("ping semaphore failed");
        return(FAIL);
    }

    pongsem = sem_open(PONG_SEM, O_CREAT, 0666, 0);
    if (SEM_FAILED == pongsem) 
    {
        if (-1 == sem_close(pingsem)) 
        {
            perror("pingsem");
        }

        perror("pong sem failed");
        return(FAIL);
    }

    for (i = 0; i < 10; ++i) 
    {
        if (-1 == sem_wait(pingsem))
        {
            if (-1 == sem_close(pingsem)) 
            {
                perror("pingsem");
            }
            if (-1 == sem_close(pongsem)) 
            {
                perror("pongsem");
            }

            perror("sem_wait failed");
            return(FAIL);
        }

        puts("\033[1;32mPing! 🏓\033[0m");

        if (-1 == sem_post(pongsem))
        {
            if (-1 == sem_close(pingsem)) 
            {
                perror("pingsem");
            }
            if (-1 == sem_close(pongsem)) 
            {
                perror("pongsem");
            }

            perror("sem_post failed");
            return(FAIL);
        }

        sleep(1);
    } 

    if (-1 == sem_close(pingsem))
    {
        perror("sem_close ping failed");
        return(FAIL);
    }

    if (-1 == sem_close(pongsem))
    {
        perror("sem_close pong failed");
        return(FAIL);
    }

    if (-1 == sem_unlink(PING_SEM))
    {
        perror("sem_unlink ping failed");
        return(FAIL);
    }

    if (-1 == sem_unlink(PONG_SEM))
    {
        perror("sem_unlink pong failed");
        return(FAIL);
    }

    return (SUCCESS);
} 
