/*****************************
 * Written by: Yanay Shem Tov
 * Descprition: Semaphore operations Implemantation
 *****************************/

 #include <stdio.h> /* printf, fprintf, sscanf, fgets, snprintf, perror */
 #include <stdlib.h> /* exit */
 #include <string.h> /* strcmp */
 #include <unistd.h> /* close */
 #include <fcntl.h>  /* open, O_CREAT, O_RDWR */
 #include <errno.h>  /* errno, EEXIST */
 #include <sys/types.h> /* key_t */
 #include <sys/ipc.h>  /* ftok, IPC_CREAT, IPC_EXCL */
 #include <sys/sem.h>  /* semget, semop, semctl, struct sembuf, SEM_UNDO, SETVAL, GETVAL */

#define SUCCESS (0)
#define FAIL (1)

#define PATH_SIZE (256)
#define PARSED_WORD_SIZE (16)

static key_t GetKey(const char *name) 
{
    char path[PATH_SIZE] = {0};
    key_t key = 0;
    int open_status = 0;

    sprintf(path, "/tmp/%s", name);

    open_status = open(path, O_CREAT | O_RDWR , 0666); 
    if (-1 == open_status ) 
    {
        perror("open");
        exit(FAIL);
    }
    if (-1 == close(open_status))
    {
        return (FAIL);
    }

    key = ftok(path, 'S');
    if (-1 == key) 
    {
        perror("ftok");
        exit(FAIL);
    }
    return (key);
}

static int ParseCommand(const char* line, char* command, int* number, int* undo)
{
    char word[PARSED_WORD_SIZE] = {0};
    int fields = 0;

    *number = 0;
    *undo = 0;

    fields = sscanf(line,"%c %d %15s", command, number, word); 
    if (1 > fields)
    {
        return (-1);
    }

    if (SUCCESS == strcmp(word, "undo") && 3 == fields)
        {
            *undo = 1;
        }

        return (fields);
}

static int CreateSemaphore(key_t key)
{
    int sem_id = 0;

    sem_id = semget(key, 1, IPC_CREAT | IPC_EXCL | 0666);

    if (-1 == sem_id) 
    {
        if (EEXIST == errno)
        {
            sem_id = semget(key, 1, 0666);
            if (-1 == sem_id)
            {
                perror("semget connect");
                exit(FAIL);
            }
            printf("Connected to existing semaphore with id %d\n", sem_id);
            return (sem_id);
        } 
        perror("semget");
        exit(FAIL);
    }
    
    if (-1 == semctl(sem_id, 0, SETVAL, 0)) 
    {
        perror("semctl");
        exit(FAIL);
    }
    printf("Semaphore created with id %d\n", sem_id);
    

    return  (sem_id);
}

static void DecrementSemaphore(int sem_id, int number, int undo)
{
    struct sembuf op;
    op.sem_num = 0;
    op.sem_op = -number;                     
    op.sem_flg = (1 == undo) ? SEM_UNDO : 0;

    if (-1 == semop(sem_id,&op, 1)) 
    {
        perror("semop Decrement");
        exit(FAIL);
    }    
}

static void IncrementSemaphore(int sem_id, int number, int undo)
{
    struct sembuf op;
    op.sem_num = 0;
    op.sem_op = number;                     
    op.sem_flg = (1 == undo) ? SEM_UNDO : 0;

    if (-1 == semop(sem_id,&op, 1)) 
    {
        perror("semop Increment");
        exit(FAIL);
    }  
}

static void PrintSemaphore(int sem_id)
{
    int value = semctl(sem_id, 0, GETVAL);
    if (-1 == value) 
    {
        perror("semctl");
        exit(FAIL);
    }
    printf("%d\n", value);
}

int main(int argc, char* argv[])
{
    char parsed_line[PATH_SIZE] = {0};
    key_t key = 0;
    int sem_id = 0;
    char command = 0;
    int number = 0;
    int undo = 0;
    int fields = 0;

    if (2 != argc) 
    {
        fprintf(stderr, "Usage: %s <name>\n", argv[0]);
        exit(FAIL);
    }

    key = GetKey(argv[1]);
    sem_id = CreateSemaphore(key);

    while (NULL != fgets(parsed_line, sizeof(parsed_line), stdin))
    {
        fields = ParseCommand(parsed_line, &command, &number, &undo);
        if (-1 == fields) 
        {
            fprintf(stdout, "Invalid command\n");
            return (FAIL);
        }
        switch (command)
        {
            case 'D':
                DecrementSemaphore(sem_id, number, undo);
                break;
            case 'I':
                IncrementSemaphore(sem_id, number, undo);
                break;
            case 'V':
                PrintSemaphore(sem_id);
                break;
            case 'X':
                return (SUCCESS);
            default:
                printf("Invalid command\n");
        }
    }

    return (SUCCESS);    
}

