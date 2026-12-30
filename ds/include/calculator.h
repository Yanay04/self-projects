/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description: calculator API
 ***********************************************/

#ifndef DS_CALCULATOR_H
#define DS_CALCULATOR_H

typedef enum status_calc
{
    SUCCESS = 0,
    MATH_ERROR,
    SYNTAX_ERROR,
    SPACE_ERROR,
    EXPRESSION_TOO_LONG,
    SYNTAX_OVERFLOW,
    MATH_OVERFLOW
} status_calc_t;

/*
 * Supported expression format:
 *
 * 1. White spaces are ignored.
 *
 * 2. Supported operators:
 *      +  -  *  /
 *
 * 3. Parentheses are supported.
 * 4. Consecutive unary signs are supported.
 *    Examples:
 *      ++1
 *      --1
 *      +-1
 *      -+1
 * 5. Decimal numbers are supported.
 *    Examples:
 *      12.5
 *      -3.14
 *
 * 6. Operator precedence is respected.
 *    Multiplication and division have higher precedence
 *    than addition and subtraction.

 * 7. Parentheses override operator precedence.

 * 8. Unbalanced parentheses result in SYNTAX_ERROR.
 * 9. Invalid expressions result in SYNTAX_ERROR.
 * 10. Division by zero results in MATH_ERROR.
 * 11. Numeric overflow results in OVERFLOW.

 * 12. The maximum supported expression length is
 *     4096 characters.
 */

/*
 * Description:
 * Evaluates the given mathematical expression.
 *
 * Return:
 *      SUCCESS           - Expression evaluated successfully.
 *      MATH_ERROR        - Mathematical error (e.g. division by zero).
 *      SYNTAX_ERROR      - Invalid expression.
 *      CALCULATOR_ERROR  - Internal calculator error.
 *      OVERFLOW          - Numeric overflow detected.
 *
 * Complexity: O(n) Time | O(n) Space
 n - number of elemnts in the expression
 * Args:
 *      expression - Null-terminated expression string.
 *      result     - Output parameter receiving the calculation result.
 */
status_calc_t CalculatorCalculate(const char* expression, double* result);

#endif /* DS_CALCULATOR_H */
