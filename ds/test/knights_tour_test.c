/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <stdio.h>  /* printf */
#include <stdlib.h> /* EXIT_SUCCESS, EXIT_FAILURE */
#include <time.h>   /* time_t, time, difftime, localtime, strftime, clock */

#include "knights_tour.h" /* KnightTour API */

#define BOARD_LENGTH (8)
#define BOARD_SIZE (64)
#define PATH_BLOCK_SIZE (16)
#define TIME_BUFFER_SIZE (32)

#define TRUE (1)
#define FALSE (0)
#define TIMEOUT (300)

#define PASS (0)
#define FAIL (1)

/***************** Test Functions *****************/

static int TestBruteForce(void);

static int TestHeuristic(void);
static int TestHeuristicStartingPositions(void);

static int RunKnightTourTest(unsigned char x, unsigned char y, int is_heuristics,
                             int should_print_path);

/***************** Validation Helpers *****************/

static int IsValidPath(const size_t path[BOARD_SIZE]);
static int IsKnightMove(size_t source, size_t destination);

/***************** Print Helpers *****************/

static void PrintRunDetails(unsigned char x, unsigned char y, int is_heuristics, int knight_status,
                            time_t start_time, time_t end_time, clock_t start_clock,
                            clock_t end_clock);

static void PrintPath(const size_t path[BOARD_SIZE]);
static void PrintBoard(const size_t path[BOARD_SIZE]);
static void FormatTime(time_t raw_time, char buffer[TIME_BUFFER_SIZE]);

int main(void)
{
    int status = PASS;

    printf("============================================================\n");
    printf("                   KNIGHT TOUR TESTS\n");
    printf("============================================================\n\n");

    if (PASS != TestBruteForce())
    {
        status = FAIL;
    }

    if (PASS != TestHeuristic())
    {
        status = FAIL;
    }

    if (PASS != TestHeuristicStartingPositions())
    {
        status = FAIL;
    }
        

    printf("============================================================\n");

    if (PASS == status)
    {
        printf("All Knight Tour tests passed successfully.\n");
    }
    else
    {
        printf("Some Knight Tour tests failed.\n");
    }

    printf("============================================================\n");

    return (status);
}

/***************** Test Functions *****************/

static int TestBruteForce(void)
{
    int status = PASS;

    printf("------------------------------------------------------------\n");
    printf("Test 1: Brute-force from position (0, 0)\n");
    printf("------------------------------------------------------------\n");

    status = RunKnightTourTest(0, 0, FALSE, TRUE);

    printf("\n");

    return (status);
}


static int TestHeuristic(void)
{
    int status = PASS;

    printf("------------------------------------------------------------\n");
    printf("Test 2: Warnsdorff heuristic from position (0, 0)\n");
    printf("------------------------------------------------------------\n");

    status = RunKnightTourTest(0, 0, TRUE, TRUE);

    printf("\n");

    return (status);
}

static int TestHeuristicStartingPositions(void)
{
    static const unsigned char positions[][2] = {{0, 0}, {7, 7}, {3, 3}, {4, 4},
                                                 {0, 4}, {7, 3}, {2, 5}, {5, 2}};

    size_t num_of_positions = 0;
    size_t i = 0;
    int status = PASS;

    num_of_positions = sizeof(positions) / sizeof(positions[0]);

    printf("------------------------------------------------------------\n");
    printf("Test 3: Heuristic from multiple starting positions\n");
    printf("------------------------------------------------------------\n\n");

    for (i = 0; i < num_of_positions; ++i)
    {
        if (PASS != RunKnightTourTest(positions[i][0], positions[i][1], TRUE, FALSE))
        {
            status = FAIL;
        }

        printf("\n");
    }

    return (status);
}

static int RunKnightTourTest(unsigned char x, unsigned char y, int is_heuristics,
                             int should_print_path)
{
    size_t path[BOARD_SIZE] = {0};
    time_t start_time = 0;
    time_t end_time = 0;
    clock_t start_clock = 0;
    clock_t end_clock = 0;
    int knight_status = FAILURE;

    start_time = time(NULL);
    start_clock = clock();

    knight_status = KnightTour(x, y, path, is_heuristics);

    end_clock = clock();
    end_time = time(NULL);

    PrintRunDetails(x, y, is_heuristics, knight_status, start_time, end_time, start_clock,
                    end_clock);

    if (TIMEOUT == knight_status)
    {
        printf("[TIMEOUT] Search exceeded the timeout limit.\n");

        return (FAIL);
    }

    if (SUCCESS != knight_status)
    {
        printf("[FAIL] KnightTour returned FAILURE.\n");

        return (FAIL);
    }

    if (TRUE != IsValidPath(path))
    {
        printf("[FAIL] KnightTour returned an invalid path.\n");

        return (FAIL);
    }

    if ((size_t) (y * BOARD_LENGTH + x) != path[0])
    {
        printf("[FAIL] Path does not begin at the requested position.\n");
        printf("Expected first cell: %lu\n", (unsigned long) (y * BOARD_LENGTH + x));
        printf("Actual first cell:   %lu\n", (unsigned long) path[0]);

        return (FAIL);
    }

    printf("[PASS] Valid knight tour found.\n");

    if (TRUE == should_print_path)
    {
        PrintPath(path);
        PrintBoard(path);
    }

    return (PASS);
}

/***************** Validation Helpers *****************/

static int IsValidPath(const size_t path[BOARD_SIZE])
{
    int visited[BOARD_SIZE] = {0};
    size_t i = 0;

    for (i = 0; i < BOARD_SIZE; ++i)
    {
        if (BOARD_SIZE <= path[i])
        {
            printf("Invalid cell index at step %lu: %lu\n", (unsigned long) i,
                   (unsigned long) path[i]);

            return (FALSE);
        }

        if (TRUE == visited[path[i]])
        {
            printf("Duplicate cell at step %lu: %lu\n", (unsigned long) i, (unsigned long) path[i]);

            return (FALSE);
        }

        visited[path[i]] = TRUE;
    }

    for (i = 0; i < BOARD_SIZE - 1; ++i)
    {
        if (TRUE != IsKnightMove(path[i], path[i + 1]))
        {
            printf("Illegal knight move between steps %lu and %lu.\n", (unsigned long) i,
                   (unsigned long) (i + 1));

            printf("Move: %lu -> %lu\n", (unsigned long) path[i], (unsigned long) path[i + 1]);

            return (FALSE);
        }
    }

    return (TRUE);
}

static int IsKnightMove(size_t source, size_t destination)
{
    int source_x = 0;
    int source_y = 0;
    int destination_x = 0;
    int destination_y = 0;
    int x_difference = 0;
    int y_difference = 0;

    source_x = (int) (source % BOARD_LENGTH);
    source_y = (int) (source / BOARD_LENGTH);

    destination_x = (int) (destination % BOARD_LENGTH);
    destination_y = (int) (destination / BOARD_LENGTH);

    x_difference = source_x - destination_x;
    y_difference = source_y - destination_y;

    if (0 > x_difference)
    {
        x_difference = -x_difference;
    }

    if (0 > y_difference)
    {
        y_difference = -y_difference;
    }

    if ((1 == x_difference && 2 == y_difference) || (2 == x_difference && 1 == y_difference))
    {
        return (TRUE);
    }

    return (FALSE);
}

/***************** Print Helpers *****************/

static void PrintRunDetails(unsigned char x, unsigned char y, int is_heuristics, int knight_status,
                            time_t start_time, time_t end_time, clock_t start_clock,
                            clock_t end_clock)
{
    char start_buffer[TIME_BUFFER_SIZE] = {0};
    char end_buffer[TIME_BUFFER_SIZE] = {0};
    double elapsed_seconds = 0.0;
    double cpu_seconds = 0.0;
    size_t start_index = 0;

    start_index = (size_t) (y * BOARD_LENGTH + x);

    FormatTime(start_time, start_buffer);
    FormatTime(end_time, end_buffer);

    elapsed_seconds = difftime(end_time, start_time);

    if ((clock_t) -1 != start_clock && (clock_t) -1 != end_clock)
    {
        cpu_seconds = (double) (end_clock - start_clock) / CLOCKS_PER_SEC;
    }

    printf("Mode:           %s\n", TRUE == is_heuristics ? "Heuristic" : "Brute Force");

    printf("Start position: (%u, %u)\n", (unsigned int) x, (unsigned int) y);

    printf("Start index:    %lu\n", (unsigned long) start_index);

    printf("Start time:     %s\n", start_buffer);
    printf("End time:       %s\n", end_buffer);

    printf("Elapsed time:   %.0f minutes, %.0f seconds\n", elapsed_seconds / 60.0,
           (double) ((long) elapsed_seconds % 60));

    printf("CPU time:       %.6f seconds\n", cpu_seconds);

    printf("Status:         ");

    if (SUCCESS == knight_status)
    {
        printf("SUCCESS\n");
    }
    else if (TIMEOUT == knight_status)
    {
        printf("TIMEOUT\n");
    }
    else
    {
        printf("FAILURE\n");
    }

    printf("\n");
}

static void PrintPath(const size_t path[BOARD_SIZE])
{
    size_t start = 0;
    size_t i = 0;

    printf("Path by step:\n\n");

    for (start = 0; start < BOARD_SIZE; start += 16)
    {
        printf("Step: ");

        for (i = start; i < start + 16; ++i)
        {
            printf("%3lu ", (unsigned long) i);
        }

        printf("\n");

        printf("Cell: ");

        for (i = start; i < start + 16; ++i)
        {
            printf("%3lu ", (unsigned long) path[i]);
        }

        printf("\n\n");
    }
}

static void PrintBoard(const size_t path[BOARD_SIZE])
{
    size_t board[BOARD_SIZE] = {0};
    size_t step = 0;
    size_t row = 0;
    size_t column = 0;

    for (step = 0; step < BOARD_SIZE; ++step)
    {
        board[path[step]] = step;
    }

    printf("Board - each number represents the visit step:\n\n");

    printf("     ");

    for (column = 0; column < BOARD_LENGTH; ++column)
    {
        printf(" %2lu", (unsigned long) column);
    }

    printf("\n");
    printf("    +------------------------\n");

    for (row = 0; row < BOARD_LENGTH; ++row)
    {
        printf("%2lu  |", (unsigned long) row);

        for (column = 0; column < BOARD_LENGTH; ++column)
        {
            printf(" %2lu", (unsigned long) board[row * BOARD_LENGTH + column]);
        }

        printf("\n");
    }

    printf("\n");
}

static void FormatTime(time_t raw_time, char buffer[TIME_BUFFER_SIZE])
{
    struct tm* time_info = NULL;

    time_info = localtime(&raw_time);

    if (NULL == time_info)
    {
        buffer[0] = '\0';

        return;
    }

    strftime(buffer, TIME_BUFFER_SIZE, "%d-%m-%Y %H:%M:%S", time_info);
}