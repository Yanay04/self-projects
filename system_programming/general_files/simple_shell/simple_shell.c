/***********************************************
 * Written by: Yanay Shem Tov
 * Descprition: implemantation of simple shell supports fork and system
 ***********************************************/

#include <stdlib.h> /* size_t */
#include <assert.h> /* assert */
#include <string.h> /* strcmp */
#include <stdio.h> /* fgets , perror */
#include <unistd.h> /* fork, exit, execvp */
#include <sys/types.h> /* pid_t */
#include <sys/wait.h> /* waitpid */

#define FALSE (0)
#define TRUE (1)

#define MAX_ARGS (64)
#define MAX_COMMAND_SIZE (1024)

typedef enum
{
    MODE_SYSTEM = 0,
    MODE_FORK,
    MODE_INVALID,

    NUM_OF_MODES
} exec_mode_t;

typedef enum shell_status
{
    SHELL_SUCCESS = 0,    /* Command executed and exited successfully. */
    INPUT_FAILURE,        /* Failed to read command from stdin. */
    SYSTEM_FAILURE,       /* system() failed to execute the command. */
    FORK_FAILURE,         /* fork() failed to create a child process. */
    EXEC_FAILURE,         /* execvp() failed to replace the child process. */
    WAIT_FAILURE,         /* waitpid() failed while waiting for the child. */
    ABNORMAL_TERMINATION, /* Command did not terminate normally. */
    COMMAND_FAILURE,      /* Command terminated with a non-zero exit status. */
    INVALID_ARGUMENTS,     /* argc is less than two arguments */  
    SHELL_EOF               /* end of input */

} shell_status_t;

void PrintError(shell_status_t status)
{
    switch (status)
    {
        case INPUT_FAILURE:
            fprintf(stderr,"Error: failed to read command\n");
            break;

        case ABNORMAL_TERMINATION:
            fprintf(stderr,"Error: command terminated abnormally\n");
            break;

        case COMMAND_FAILURE:
            fprintf(stderr,"Error: command returned failure status\n");
            break;

        case SYSTEM_FAILURE:
        case FORK_FAILURE:
        case EXEC_FAILURE:
        case WAIT_FAILURE:
        case SHELL_SUCCESS:
            break;

        default:
            fprintf(stderr,"Unknown shell error\n");
            break;
    }
}

static shell_status_t ReadCommand(char* buffer, size_t size)
{
    char* new_line = NULL;

    assert(NULL != buffer);

    if (NULL == fgets(buffer, size, stdin)) 
    {
         if (feof(stdin))
        {
            return (SHELL_EOF);   
        }
        return (INPUT_FAILURE);
    }

    new_line = strchr(buffer, '\n');
    if (NULL != new_line) 
    {
        *new_line = '\0';
    }    

    return (SHELL_SUCCESS);
}

int IsExitCommand(const char* command)
{
    return (0 == strcmp(command, "exit"));
}

static shell_status_t ExecuteSystem(const char* command)
{
    int status = 0;

    status = system(command);
    
    if (-1 == status) 
    {
        perror("system");
        return (SYSTEM_FAILURE);
    }

    if (FALSE == WIFEXITED(status))
    {
        return (ABNORMAL_TERMINATION);
    }

    if (0 != WEXITSTATUS(status))
    {
        return (COMMAND_FAILURE);
    }

    return (SHELL_SUCCESS);
}

static shell_status_t ExecuteFork(char* command)
{
    char* bash_argv[4];
    pid_t pid = 0;
    int status = 0;

    bash_argv[0] = "bash";
    bash_argv[1] = "-c";
    bash_argv[2] = command;
    bash_argv[3] = NULL;

    pid = fork();
    if (0 > pid) 
    {
        perror("fork");
        return (FORK_FAILURE);
    }
    else if (0 == pid) 
    {
        if (-1 == execv("/bin/bash", bash_argv)) 
        {
            perror("execv");
            exit(FORK_FAILURE);
        }
    }

    else 
    {
        if (-1 == waitpid(pid, &status, 0))
        {
            perror("waitpid");
            return (WAIT_FAILURE);
        }

        if (FALSE == WIFEXITED(status))
        {
            return (ABNORMAL_TERMINATION);
        }

        if (0 != WEXITSTATUS(status))
        {
            return (COMMAND_FAILURE);
        }
    }

    return (SHELL_SUCCESS);
}

static shell_status_t ShellLoop(exec_mode_t mode)
{
    char command[MAX_COMMAND_SIZE];
    int status = 0;

    while (TRUE) 
    {
        printf("\033[0;Shem Tov's shell> \033[0m");
        fflush(stdout);

        if (SHELL_SUCCESS != ReadCommand(command, MAX_COMMAND_SIZE))
        {
            PrintError(status);
            break;
        }

        if (TRUE == IsExitCommand(command)) 
        {
            break;
        }
    
        switch (mode) 
        {
                case MODE_SYSTEM:
                    status = ExecuteSystem(command);
                    break;

                case MODE_FORK:
                    status = ExecuteFork(command);
                    break;
                    
                default:
                    break;    
        }

        if (SHELL_SUCCESS != status) 
        {
            PrintError(status);
        }
    }

    return (SHELL_SUCCESS);
}

int RunShell(int argc, char *argv[])
{
    exec_mode_t mode = MODE_INVALID;

    if (2 != argc) 
    {
        return (INVALID_ARGUMENTS);
    }

    if (0 == strcmp(argv[1], "system")) 
    {
        mode = MODE_SYSTEM;
    }
    else if (0 == strcmp(argv[1], "fork")) 
    {
        mode = MODE_FORK;
    }
    else 
    {
        return (mode);
    }

    return (ShellLoop(mode));
}

int main(int argc, char* argv[])
{
    shell_status_t status = SHELL_SUCCESS;

    status = RunShell(argc, argv);

    if (SHELL_SUCCESS != status)
    {
        PrintError(status);
        return (EXIT_FAILURE);
    }

    return (EXIT_SUCCESS);
}
