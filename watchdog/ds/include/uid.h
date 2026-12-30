/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: unique identifier API
 * including number, process id, time and ip address.
 *****************************/

#ifndef WD_UID_H_
#define WD_UID_H_

#include <sys/types.h> /* pid_t */
#include <stdio.h> /* size_t */

typedef struct uid
{
    size_t counter;
    pid_t pid;
    time_t time;
    char ip[16];
}unique_id_t;

/* invalid UID for fail cases */
extern const unique_id_t global_UID_Bad;

/*
       Description: Creates unique identifier.
       
       Return: new uid , bad uid on fail.
       Complexity: O(1) time | O(1) space
    */
unique_id_t UIDCreate(void);

    /*
       Description: checks if 2 uids are the same.
       
       Return: 1 if True, 0 if diffrent.
       Complexity:  time O(1)| O(1)space
       Args: uid1, uid2
    */
int UIDIsSame(const unique_id_t uid1, const unique_id_t uid2);

#endif /* WD_UID_H_ */
