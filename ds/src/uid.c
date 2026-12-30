/*****************************
 * Written by: Yanay Shem Tov
 *****************************/


#define _POSIX_C_SOURCE 200809L /* for popen, inform the compiler reveals system calls */
#include <pthread.h> /* pthread_mutex_t, pthread_mutex_lock, pthread_mutex_unlock */
#include <unistd.h> /* pid_t */
#include <time.h> /* time stamp */
#include <string.h> /* strncpy*/
#include "uid.h" /* Header File */

const unique_id_t global_UID_Bad = {-1,0,0, ""};

static char* GetIpAddress(char* ip)
{
    
    FILE* f = popen("hostname -I", "r");
    if (NULL == f)
    {
        return (NULL);
    }

    if (NULL == fgets(ip, sizeof(ip), f))
    {
        pclose(f);
        return (NULL);
    }

    pclose(f);

    return (ip);

}

unique_id_t UIDCreate(void)
{
    unique_id_t uid;
    static size_t counter = 0; 
    static pthread_mutex_t counter_lock = PTHREAD_MUTEX_INITIALIZER;

    uid.time = time(NULL);
    if ((time_t) - 1 == uid.time) 
    {
        return (global_UID_Bad);
    }

    uid.counter = ++counter;
    if (0 != pthread_mutex_unlock(&counter_lock))
    {
        return (global_UID_Bad);
    }

    uid.pid = getpid();
    
    if (NULL == GetIpAddress(uid.ip))
    {
        return (global_UID_Bad);
    }

    return (uid);
}

 
int UIDIsSame(const unique_id_t uid1, const unique_id_t uid2)
{
    return (uid1.counter == uid2.counter && uid1.time == uid2.time && uid1.pid == uid2.pid && strcmp(uid1.ip ,uid2.ip) == 0);
}


