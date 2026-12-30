/*****************************
 * Written by: Yanay Shem Tov
 *****************************/
#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h> /* perror */
#include <unistd.h> /* fork */
#include <sys/types.h> /* pid_t */
#include <pthread.h> /* pthread_create, pthred_join() */
#include <string.h> /* strerror */
#include <stdlib.h> /* atoll */

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)

static size_t SumResults(size_t number)
{
    size_t i = 0;
    size_t sum = 0;

    #pragma omp parallel for reduction(+ : sum)
    for (i = 1; i <= number; i++) 
    {
        if (0 == number % i) 
        {
            sum += i;
        }
    }

    return (sum);
}

int main(int argc, char* argv[])
{
    size_t number = 0;
    time_t start = 0;

    if (2 != argc) 
    {
        fprintf(stderr, "Usage: %s <number>\n", argv[0]);
        return (FAIL);
    }

    number = atoll(argv[1]);

    printf("Calculating sum of divisors for: %lu\n", number);

    start = time(NULL);
    
    printf("Sum of divisors: %lu\n", SumResults(number));
    
    printf("Execution time: %ld seconds\n", time(NULL) - start);
    
    return (SUCCESS);
}

