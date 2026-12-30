/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <time.h> /* time_t */
#include <assert.h> /* assertion checking */

#include "bit_array.h" /* bit array API */
#include "knights_tour.h" /* knights tour API */

#define TRUE (1)
#define FALSE (0)

#define BOARD_WIDTH (8)
#define BOARD_HEIGHT (8)
#define BOARD_SIZE ((BOARD_HEIGHT) * (BOARD_WIDTH))
#define NUM_MOVES (8) 

#define TIMEOUT_IN_SECONDS (300)

#define POSITION_TO_INDEX(x, y) ((size_t)((y) * BOARD_WIDTH) + (x))

static int g_is_heuristics = FALSE;
static time_t g_start_time = 0;

static const int moves_lut[NUM_MOVES][2] =
{
    {2,1},
    {1,2},
    {-1,2},
    {-2,1},
    {-2,-1},
    {-1,-2},
    {1,-2},
    {2,-1}
};

/* ================ Helpers Declarations =================== */

static int IsInBoard(const int x, const int y);
static int IsValidMove(bit_arr_t visited ,int x, int y);

static size_t GetPossibleMoves(bit_arr_t visited, int x, int y,  int moves[NUM_MOVES][2]);
static void SortMovesByDegree(bit_arr_t visited, int moves[NUM_MOVES][2], size_t moves_number);

static int SolveKnightTour(bit_arr_t visited, int x, int y, size_t step, size_t path[BOARD_SIZE]);

/*=============== API Function ================= */
int KnightTour(const unsigned char x, const unsigned char y, size_t path[BOARD_SIZE], int Is_Heuristics)
{
    bit_arr_t visited = 0;
    
    assert(NULL != path);
    assert(BOARD_WIDTH > x);
    assert(BOARD_HEIGHT > y);

    visited = BitArrCreate();
    g_is_heuristics = Is_Heuristics;
    g_start_time = time(NULL);

    return (SolveKnightTour(visited, x,  y,  0, path));
}

/* ==================== Helpers ===================== */
static int IsInBoard(const int x, const int y)
{
    return (x >= 0 && x < BOARD_WIDTH && y >= 0 && y < BOARD_HEIGHT);
}

static int IsValidMove(bit_arr_t visited ,int x, int y)
{
    size_t bit_index = 0;

    if (FALSE == IsInBoard(x, y))
    {
        return (FALSE);
    }
    bit_index = POSITION_TO_INDEX(x, y);

    return (0 == GetVal(visited, bit_index));
}

static size_t GetPossibleMoves(bit_arr_t visited, int x, int y,  int possible_moves[NUM_MOVES][2])
{
    int i = 0;
    int next_x = 0;
    int next_y = 0;
    int count = 0;

    for (i = 0; i < NUM_MOVES; i++) 
    {
        next_x = x + moves_lut[i][0];
        next_y = y + moves_lut[i][1];

        if (TRUE == IsValidMove(visited, next_x, next_y))
        {
            possible_moves[count][0] = next_x;
            possible_moves[count][1] = next_y;
            count++;
        }
    }

    return (count);
}

static int SolveKnightTour(bit_arr_t visited, int x, int y, size_t step, size_t path[BOARD_SIZE])
{
    size_t i = 0;
    size_t moves_num = 0;
    int possible_moves[NUM_MOVES][2];
    int result_status = 0;

    if (TIMEOUT_IN_SECONDS <= time(NULL) - g_start_time) 
    {
        return (TIMEOUT);
    }

    visited = SetOn(visited, POSITION_TO_INDEX(x, y));
    path[step] = POSITION_TO_INDEX(x, y);

    if (BOARD_SIZE - 1 == step) 
    {
        return (SUCCESS);
    }

    moves_num = GetPossibleMoves(visited, x,  y, possible_moves);

    if (TRUE == g_is_heuristics) 
    {
        SortMovesByDegree(visited, possible_moves,  moves_num);
    }

    for (i = 0; i < moves_num; i++) 
    {
        result_status = SolveKnightTour(visited, possible_moves[i][0], possible_moves[i][1], step + 1 , path);
        if (SUCCESS == result_status) 
        {
            return (result_status);
        }
        if (TIMEOUT == result_status) 
        {
            return (TIMEOUT);
        }
    }

    return (FAILURE);
}

static void SortMovesByDegree(bit_arr_t visited, int moves[NUM_MOVES][2], size_t moves_number)
{
    size_t i = 0;
    size_t j = 0;
    size_t curr_degree = 0;
    size_t min_degree = 0;
    int min_idx = 0;
    int tmp = 0;
    int unused_moves[NUM_MOVES][2];

    for (i = 0; i < moves_number ; i++) 
    {
        min_idx = i;
        min_degree = GetPossibleMoves(visited, moves[min_idx][0], moves[min_idx][1],unused_moves);
        
        for (j = i + 1; j < moves_number; j++) 
        {
            curr_degree = GetPossibleMoves(visited, moves[j][0], moves[j][1], unused_moves);
        
            if (curr_degree < min_degree) 
            {
                min_idx = j;
                min_degree = curr_degree;
            }
        }

        tmp = moves[i][0];
        moves[i][0] = moves[min_idx][0];
        moves[min_idx][0] = tmp;

        tmp = moves[i][1];
        moves[i][1] = moves[min_idx][1];
        moves[min_idx][1] = tmp;
    }
}
