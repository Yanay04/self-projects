/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description: knights_tour API
 ***********************************************/

#ifndef DS_KNIGHTS_TOUR_H
#define DS_KNIGHTS_TOUR_H

#include <stddef.h> /* size_t */

typedef enum knight_tour_status
{
    SUCCESS = 0,
    FAILURE,
    TIMEOUT
} knight_tour_status_t;


/*
Description:
   Finds a Knight's Tour path on an 8x8 chessboard starting from the
   given position using both brute-force backtracking and Warnsdorff heuristic.

   Return:
   SUCCESS  - a valid tour was found.
   FAIL     - no valid tour exists.
   TIMEOUT  - search exceeded the timeout limit.

   Complexity: Depends on the selected search method.
   Args:
   x              - starting column (0-7).
   y              - starting row (0-7).
   path           - output array that stores the tour as board indices.
   Is_Heuristics  - 1 to use Warnsdorff heuristic, 0 for brute-force.

   Special cases:
   The starting position must be inside the board.
*/
int KnightTour(const unsigned char x, const unsigned char y, size_t path[64], int Is_Heuristics);

#endif /* DS_KNIGHTS_TOUR_H */
