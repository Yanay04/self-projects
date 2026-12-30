/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <stdio.h> /* printf */

#include "calculator.h" /* Calculator API */

#define EPSILON (0.000001)

#define GREEN "\033[1;32m"
#define RED "\033[1;31m"
#define RESET "\033[0m"

#define STACK_CAPACITY (4096)
#define TOO_LONG_EXPR_LEN (STACK_CAPACITY + 1)

static int TestCalculate(const char* expression, status_calc_t expected_status,
                         double expected_result);

static int DoubleEqual(double num1, double num2);
static const char* StatusToString(status_calc_t status);
static int TestTooLongExpression(void);

int main(void)
{
    int fails = 0;

    printf("========== Calculator Test ==========\n\n");

    printf("----- Basic -----\n");
    fails += TestCalculate("5", SUCCESS, 5);
    fails += TestCalculate("-5", SUCCESS, -5);
    fails += TestCalculate("--5", SUCCESS, 5);
    fails += TestCalculate("---5", SUCCESS, -5);

    printf("\n----- Arithmetic -----\n");
    fails += TestCalculate("2+3", SUCCESS, 5);
    fails += TestCalculate("10-7", SUCCESS, 3);
    fails += TestCalculate("2*3", SUCCESS, 6);
    fails += TestCalculate("20/5", SUCCESS, 4);

    printf("\n----- Priority -----\n");
    fails += TestCalculate("2+3*4", SUCCESS, 14);
    fails += TestCalculate("(2+3)*4", SUCCESS, 20);
    fails += TestCalculate("((2+3)*4)", SUCCESS, 20);
    fails += TestCalculate("10/(2+3)", SUCCESS, 2);
    fails += TestCalculate("2*3+4*5", SUCCESS, 26);
    fails += TestCalculate("2+3*4-5", SUCCESS, 9);

    printf("\n----- Signs -----\n");
    fails += TestCalculate("5 + +5", SUCCESS, 10);
    fails += TestCalculate("5 + -5", SUCCESS, 0);
    fails += TestCalculate("5 + --5", SUCCESS, 10);
    fails += TestCalculate("5 + ---5", SUCCESS, 0);
    fails += TestCalculate("5 + - - + + - 5", SUCCESS, 0);

    printf("\n----- Spaces -----\n");
    fails += TestCalculate("   5", SUCCESS, 5);
    fails += TestCalculate("5     +     7", SUCCESS, 12);
    fails += TestCalculate("5 +    ---4", SUCCESS, 1);

    printf("\n----- Decimal -----\n");
    fails += TestCalculate("2.5+1.5", SUCCESS, 4);
    fails += TestCalculate("5.5*2", SUCCESS, 11);

        printf("\n----- Power -----\n");

    fails += TestCalculate("2^3", SUCCESS, 8);
    fails += TestCalculate("2^0", SUCCESS, 1);
    fails += TestCalculate("5^1", SUCCESS, 5);
    fails += TestCalculate("0^5", SUCCESS, 0);
    fails += TestCalculate("(-2)^3", SUCCESS, -8);
    fails += TestCalculate("(-2)^4", SUCCESS, 16);

    fails += TestCalculate("2^3^2", SUCCESS, 512);
    fails += TestCalculate("(2^3)^2", SUCCESS, 64);
    fails += TestCalculate("2^(3^2)", SUCCESS, 512);

    fails += TestCalculate("2^3*4", SUCCESS, 32);
    fails += TestCalculate("2*3^2", SUCCESS, 18);
    fails += TestCalculate("(2*3)^2", SUCCESS, 36);
    fails += TestCalculate("2^2^2^2", SUCCESS, 65536);

    fails += TestCalculate("2^-3", SUCCESS, 0.125);
    fails += TestCalculate("2^-2", SUCCESS, 0.25);
    fails += TestCalculate("0^0", SUCCESS, 1);
    fails += TestCalculate("2^2.5", SUCCESS, 5.656854249492380);

    printf("\n----- Errors -----\n");
    fails += TestCalculate("", SYNTAX_ERROR, 0);
    fails += TestCalculate("+", SYNTAX_ERROR, 0);
    fails += TestCalculate("()", SYNTAX_ERROR, 0);
    fails += TestCalculate("5+", SYNTAX_ERROR, 0);
    fails += TestCalculate("*5", SYNTAX_ERROR, 0);
    fails += TestCalculate("5**2", SYNTAX_ERROR, 0);
    fails += TestCalculate("(5+2", SYNTAX_ERROR, 0);
    fails += TestCalculate("5+)", SYNTAX_ERROR, 0);
    fails += TestCalculate("abc", SYNTAX_ERROR, 0);
    fails += TestCalculate("5/0", MATH_ERROR, 0);
    fails += TestCalculate("0^-5", MATH_OVERFLOW, 0);

    printf("\n----- Overflow -----\n");
    fails += TestCalculate("1e10000", SYNTAX_OVERFLOW, 0);
    fails += TestCalculate("1e308+1e308", MATH_OVERFLOW, 0);
    fails += TestCalculate("1e308*2", MATH_OVERFLOW, 0);
    fails += TestCalculate("-1e308-1e308", MATH_OVERFLOW, 0);

    printf("\n----- Input Length -----\n");
    fails += TestTooLongExpression();

    printf("\n=====================================\n");

    if (0 == fails)
    {
        printf(GREEN "ALL TESTS PASSED\n" RESET);
    }
    else
    {
        printf(RED "FAILED TESTS: %d\n" RESET, fails);
    }

    return (fails);
}

static int TestCalculate(const char* expression, status_calc_t expected_status,
                         double expected_result)
{
    double result = 0;
    status_calc_t status = SUCCESS;

    status = CalculatorCalculate(expression, &result);

    if (expected_status != status)
    {
        printf(RED "[FAIL]" RESET " %-30s "
                   "Expected Status: %s (%d)  Got: %s (%d)\n",
               expression, StatusToString(expected_status), expected_status, StatusToString(status),
               status);

        return (1);
    }

    if (SUCCESS == status && !DoubleEqual(result, expected_result))
    {
        printf(RED "[FAIL]" RESET " %-30s "
                   "Expected: %.6f  Got: %.6f\n",
               expression, expected_result, result);

        return (1);
    }

    if (SUCCESS == status)
    {
        printf(GREEN "[PASS]" RESET " %-30s "
                     "Result: %.6f  Status: %s (%d)\n",
               expression, result, StatusToString(status), status);
    }
    else
    {
        printf(GREEN "[PASS]" RESET " %-30s "
                     "Status: %s (%d)\n",
               expression, StatusToString(status), status);
    }

    return (0);
}

static int TestTooLongExpression(void)
{
    char expression[TOO_LONG_EXPR_LEN + 1] = {0};
    size_t i = 0;
    double result = 0;
    status_calc_t status = SUCCESS;

    for (i = 0; i < TOO_LONG_EXPR_LEN; ++i)
    {
        expression[i] = '1';
    }

    expression[TOO_LONG_EXPR_LEN] = '\0';

    status = CalculatorCalculate(expression, &result);

    if (EXPRESSION_TOO_LONG != status)
    {
        printf(RED "[FAIL]" RESET " Expression Longer Than Limit "
                   "Expected Status: %s (%d)  Got: %s (%d)\n",
               StatusToString(EXPRESSION_TOO_LONG), EXPRESSION_TOO_LONG, StatusToString(status),
               status);

        return (1);
    }

    printf(GREEN "[PASS]" RESET " Expression Longer Than Limit "
                 "Status: %s (%d)\n",
           StatusToString(status), status);

    return (0);
}

static int DoubleEqual(double num1, double num2)
{
    double diff = num1 - num2;

    if (0 > diff)
    {
        diff = -diff;
    }

    return (diff < EPSILON);
}

static const char* StatusToString(status_calc_t status)
{
    switch (status)
    {
        case SUCCESS:
            return ("SUCCESS");

        case MATH_ERROR:
            return ("MATH_ERROR");

        case SYNTAX_ERROR:
            return ("SYNTAX_ERROR");

        case SPACE_ERROR:
            return ("SPACE_ERROR");

        case EXPRESSION_TOO_LONG:
            return ("EXPRESSION_TOO_LONG");

        case SYNTAX_OVERFLOW:
            return ("SYNTAX_OVERFLOW");

        case MATH_OVERFLOW:
            return ("MATH_OVERFLOW");

        default:
            return ("UNKNOWN_STATUS");
    }
}