#include <stdio.h> /* printf*/
#include <unistd.h> /* sleep */

int main(void)
{
    int i = 0;

    for (i = 1; i < 6; i++) 
    {
        printf("running... %d\n", i);
        sleep(1);
    }

    printf("done!\n");

    return (0);
}