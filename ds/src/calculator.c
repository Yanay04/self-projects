/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/
 
 #include <assert.h> /* assertion checking */
 #include <stdlib.h>  /* memory allocation, free*/
 #include <ctype.h> /* isspace*/
 #include <float.h> /* max double, min double*/
 #include <errno.h> /* errno, ERANGE */
 #include <math.h> /* pow function */
 
 #include "stack.h" /* Stack API */ 
 #include "calculator.h" /* calculator API */

 #define STACK_CAPACITY 4096
 #define TRUE 1
 #define FALSE 0
 
 typedef enum state
{
    STATE_WAIT_FOR_VALUE,
    STATE_WAIT_FOR_OPERATOR,
    STATE_ERROR,

    NUM_STATES
}calc_state_t;

typedef enum event
{
    EVENT_NUMBER = 0,
    EVENT_LEFT_OPERATOR,
    EVENT_RIGHT_OPERATOR,
    EVENT_OPEN_PAREN,
    EVENT_CLOSE_PAREN,
    EVENT_SPACE,
    EVENT_INVALID,

    NUM_EVENTS
} event_t;

typedef enum 
{
    OPER_SUCCESS = 0,
    OPER_MATH_ERROR,
    OPER_OVERFLOW

}operator_status_t;

typedef enum
{
    LEFT_ASSOC = 0,
    RIGHT_ASSOC
}assoc_t;

typedef struct calculator
{
    stack_t* values_stack;
    stack_t* operator_stack;
    calc_state_t curr_state;
}calculator_t;

/* ========== Helper Functions ========== */
static status_calc_t CalculatorInit(calculator_t* calculator);
static status_calc_t CalculatorParse(calculator_t* calc, const char* exp);
static void CalculatorCleanUp(calculator_t* calc);
static void InitLutTables(void);
static int IsOverFlow(double num);

/* ========== Operator Functions ==========*/
typedef operator_status_t (*operator_action_t)(double left, double right, double* result);

typedef struct operator_info
{
    int priority;
    operator_action_t action;
    assoc_t assoc;
} operator_info_t;

static operator_info_t g_Priority_table[256]; /* LUT for operator Priority */
static event_t g_event_table[256]; /* LUT for events */

static status_calc_t ApplyOperator(calculator_t* calc);

static operator_status_t Add(double left, double right, double* result);
static operator_status_t Subtract(double left, double right, double* result);
static operator_status_t Multiply(double left, double right, double* result);
static operator_status_t Divide(double left, double right, double* result);
static operator_status_t Pow(double left, double right, double* result);

/* ========== Action Functions ========== */
typedef status_calc_t (*calc_action_t)(calculator_t* calc,const char** token);

static status_calc_t ActionReadNumber(calculator_t* calc, const char** token);
static status_calc_t ActionHandleLeftOperator(calculator_t* calc, const char** token);
static status_calc_t ActionHandleRightOperator(calculator_t* calc, const char** token);
static status_calc_t ActionHandleOpenParen(calculator_t* calc, const char** token);
static status_calc_t ActionHandleCloseParen(calculator_t* calc, const char** token);
static status_calc_t ActionIgnoreSpace(calculator_t* calc, const char** token);
static status_calc_t ActionHandleError(calculator_t* calc, const char** token);

/*========== FSM ===========*/
typedef struct transition
{
    calc_action_t action;
    calc_state_t next;
}transition_t;

static const transition_t g_TransitionTable[NUM_STATES][NUM_EVENTS] =
{
/*================ STATE_WAIT_FOR_VALUE =================*/
{
/* NUMBER       */ {ActionReadNumber,      STATE_WAIT_FOR_OPERATOR},
/* EVENT_LEFT_OPERATOR */ {ActionReadNumber,     STATE_WAIT_FOR_OPERATOR},
/* EVENT_RIGHT OPERATOR */{ActionHandleError,                STATE_ERROR},
/* OPEN_PAREN   */ {ActionHandleOpenParen,   STATE_WAIT_FOR_VALUE},
/* CLOSE_PAREN  */ {ActionHandleError,     STATE_ERROR},
/* SPACE        */ {ActionIgnoreSpace,     STATE_WAIT_FOR_VALUE},
/* INVALID      */ {ActionHandleError,     STATE_ERROR}
},

/*=============== STATE_WAIT_FOR_OPERATOR ==============*/
{
/* NUMBER       */ {ActionHandleError,     STATE_ERROR},
/* EVENT_LEFT_OPERATOR*/ {ActionHandleLeftOperator, STATE_WAIT_FOR_VALUE},
/* EVENT_RIGHT OPERATOR */{ActionHandleRightOperator, STATE_WAIT_FOR_VALUE},
/* OPEN_PAREN   */ {ActionHandleError,     STATE_ERROR},
/* CLOSE_PAREN  */ {ActionHandleCloseParen,STATE_WAIT_FOR_OPERATOR},
/* SPACE        */ {ActionIgnoreSpace,     STATE_WAIT_FOR_OPERATOR},
/* INVALID      */ {ActionHandleError,     STATE_ERROR}
},

/*=================== STATE_ERROR ======================*/
{
/* NUMBER       */ {ActionHandleError,     STATE_ERROR},
/* OPERATOR     */ {ActionHandleError,     STATE_ERROR},
/* OPEN_PAREN   */ {ActionHandleError,     STATE_ERROR},
/* CLOSE_PAREN  */ {ActionHandleError,     STATE_ERROR},
/* SPACE        */ {ActionHandleError,     STATE_ERROR},
/* INVALID      */ {ActionHandleError,     STATE_ERROR}
}
};

/*========== API Function ==========*/

status_calc_t CalculatorCalculate(const char* expression, double* result)
{
    calculator_t calculator = {0};
    status_calc_t status = 0;

    assert(NULL != expression);
    assert(NULL != result);

    if (STACK_CAPACITY < strlen(expression)) 
    {
        return (EXPRESSION_TOO_LONG);
    }

    InitLutTables();

    status = CalculatorInit(&calculator);
    if (SUCCESS != status) 
    {
        return (status);
    }

    status = CalculatorParse(&calculator, expression);

    if (SUCCESS == status)
    {
        while (TRUE != IsStackEmpty(calculator.operator_stack))
        {
            status = ApplyOperator(&calculator);

            if (SUCCESS != status)
            {
                break;
            }
        }
    }

    if (SUCCESS == status)
    {
        if (1 != StackSize(calculator.values_stack))
        {
            status = SYNTAX_ERROR;
        }
        else
        {
            *result = *(double *)StackPeek(calculator.values_stack);
        }
    }

    CalculatorCleanUp(&calculator);

    return (status);
}

static status_calc_t CalculatorInit(calculator_t* calculator)
{
    calculator->operator_stack = StackCreate(STACK_CAPACITY, sizeof(char));
    if (NULL == calculator->operator_stack) 
    {
        return (SPACE_ERROR);
    }

    calculator->values_stack = StackCreate(STACK_CAPACITY, sizeof(double));
    if (NULL == calculator->values_stack) 
    {
        StackDestroy(calculator->operator_stack);
        calculator->operator_stack = NULL;

        return (SPACE_ERROR);
    }

    calculator->curr_state = STATE_WAIT_FOR_VALUE;

    return (SUCCESS);
}

static void CalculatorCleanUp(calculator_t* calc)
{
    assert(NULL != calc);

    StackDestroy(calc->operator_stack);
    calc->operator_stack = NULL;

    StackDestroy(calc->values_stack);
    calc->values_stack = NULL;

    calc->curr_state = STATE_WAIT_FOR_VALUE;
}

static status_calc_t CalculatorParse(calculator_t* calc, const char* exp)
{
    status_calc_t status = 0;
    event_t event;

    assert(NULL != calc);
    assert(NULL != exp);

    while ('\0' != *exp) 
    {
        event = g_event_table[(unsigned char)*exp];
        status = g_TransitionTable[calc->curr_state][event].action(calc, &exp);
        if (SUCCESS != status) 
        {
            break;
        }
        calc->curr_state = g_TransitionTable[calc->curr_state][event].next;
    }

    return (status);
}

static void InitLutTables(void)
{
    int i = 0;
    for (i = 0; i < 256; i++) 
    {
        g_Priority_table[i].priority = 0;
        g_Priority_table[i].action = NULL;
        g_Priority_table[i].assoc = LEFT_ASSOC;
        g_event_table[i] = EVENT_INVALID;
    }

    for (i = '0'; i <= '9'; i++) 
    {
        g_event_table[i] = EVENT_NUMBER;
    }

    g_event_table[(unsigned char) ' '] = EVENT_SPACE;
    g_event_table[(unsigned char) '\t'] = EVENT_SPACE;
    g_event_table[(unsigned char) '\n'] = EVENT_SPACE;
    g_event_table[(unsigned char) '\r'] = EVENT_SPACE;
    g_event_table[(unsigned char) '\v'] = EVENT_SPACE;
    g_event_table[(unsigned char) '\f'] = EVENT_SPACE;

    g_event_table[(unsigned char)'-'] = EVENT_LEFT_OPERATOR;
    g_Priority_table[(unsigned char)'-'].priority = 1;
    g_Priority_table[(unsigned char)'-'].action = Subtract;

    g_event_table[(unsigned char)'+'] = EVENT_LEFT_OPERATOR;
    g_Priority_table[(unsigned char)'+'].priority = 1;
    g_Priority_table[(unsigned char)'+'].action = Add;

    g_event_table[(unsigned char)'*'] = EVENT_LEFT_OPERATOR;
    g_Priority_table[(unsigned char)'*'].priority = 2;
    g_Priority_table[(unsigned char)'*'].action = Multiply;

    g_event_table[(unsigned char)'/'] = EVENT_LEFT_OPERATOR;
    g_Priority_table[(unsigned char)'/'].priority = 2;
    g_Priority_table[(unsigned char)'/'].action = Divide;

    g_event_table[(unsigned char)'^'] = EVENT_RIGHT_OPERATOR;
    g_Priority_table[(unsigned char)'^'].priority = 3;
    g_Priority_table[(unsigned char)'^'].action = Pow;
    g_Priority_table[(unsigned char)'^'].assoc = RIGHT_ASSOC;

    g_event_table[(unsigned char)'('] = EVENT_OPEN_PAREN;
    g_event_table[(unsigned char)')'] = EVENT_CLOSE_PAREN;

}

static status_calc_t ApplyOperator(calculator_t* calc)
{
    double operand1 = 0;
    double operand2 = 0;
    char operator = 0;
    double result = 0;
    operator_status_t status = OPER_SUCCESS;

    assert(NULL != calc);

    if (2 > StackSize(calc->values_stack) || TRUE == IsStackEmpty(calc->operator_stack)) 
    {
        return (SYNTAX_ERROR);
    }

    operand2 = *(double*)StackPeek(calc->values_stack);
    StackPop(calc->values_stack);

    operand1 = *(double*)StackPeek(calc->values_stack);
    StackPop(calc->values_stack);

    operator = *(char*)StackPeek(calc->operator_stack);
    StackPop(calc->operator_stack);

    if (NULL == g_Priority_table[(unsigned char)operator].action)
    {
        return (SYNTAX_ERROR);
    }

    status = g_Priority_table[(unsigned char)operator].action(operand1, operand2, &result);
    
       switch (status)
    {
        case OPER_MATH_ERROR:
            return (MATH_ERROR);

        case OPER_OVERFLOW:
            return (MATH_OVERFLOW);

        default:
            break;
    }

    StackPush(calc->values_stack, &result);

    return (SUCCESS);
}

static int IsOverFlow(double num)
{
    return (num > DBL_MAX || num < -DBL_MAX);
}

static operator_status_t Add(double left, double right, double* result)
{
    double tmp = 0;
    tmp = left + right;

    if (TRUE == IsOverFlow(tmp)) 
    {
        return (OPER_OVERFLOW);
    }

    *result = tmp;

    return (OPER_SUCCESS);
}
static operator_status_t Subtract(double left, double right, double* result)
{
    double tmp = 0;
    tmp = left - right;

    if (TRUE == IsOverFlow(tmp)) 
    {
        return (OPER_OVERFLOW);
    }

    *result = tmp;

    return (OPER_SUCCESS);
}
static operator_status_t Multiply(double left, double right, double* result)
{
    double tmp = 0;

    tmp = left * right;

    if (TRUE == IsOverFlow(tmp)) 
    {
        return (OPER_OVERFLOW);
    }

    *result = tmp;

    return (OPER_SUCCESS);
}
static operator_status_t Divide(double left, double right, double* result)
{
    double tmp = 0;

    if (0 == right) 
    {
        return (OPER_MATH_ERROR);
    }

    tmp = left / right;

    if (TRUE == IsOverFlow(tmp)) 
    {
        return (OPER_OVERFLOW);
    }

    *result = tmp;

    return (OPER_SUCCESS);
}

static operator_status_t Pow(double left, double right, double* result)
{
    double tmp = 0;
    errno = 0;

   tmp = pow(left, right);

   if (EDOM == errno) 
   {
    return (OPER_MATH_ERROR);
   }

   if (TRUE == IsOverFlow(tmp) || errno == ERANGE) 
   {
        return (OPER_OVERFLOW);
   }

   *result = tmp;

   return (OPER_SUCCESS);
}

static status_calc_t ActionReadNumber(calculator_t* calc, const char** token)
{
    char* end = NULL;
    double num = 0;
    double sign = 1;

    assert(NULL != calc);
    assert(NULL != token);
    assert(NULL != *token);

    while ('-' == **token || '+' == **token || isspace(**token)) 
    {
        if ('-' == **token) 
        {
            sign = -sign;
        }

        ++*token;
    }

    errno = 0;
    num = strtod(*token,&end);
    if (end == *token)
    {
        return (SYNTAX_ERROR);
    }

    if (ERANGE == errno) 
    {
        return (SYNTAX_OVERFLOW);
    }

    num *= sign;
    StackPush(calc->values_stack, &num);
    *token = end;

    return (SUCCESS);
}

static status_calc_t ActionHandleLeftOperator(calculator_t* calc, const char** token)
{
    char top = 0;
    status_calc_t status = 0;

    assert(NULL != calc);
    assert(NULL != token);
    assert(NULL != *token);

    while (TRUE != IsStackEmpty(calc->operator_stack)) 
    {
        top = *(char*)StackPeek(calc->operator_stack);

        if (g_Priority_table[(unsigned char)**token].priority > g_Priority_table[(unsigned char)top].priority) 
        {
            break;
        }

        status = ApplyOperator(calc);
        if (SUCCESS != status) 
        {
            return (status);
        }
    }
    
    StackPush(calc->operator_stack, *token);
    
    ++(*token);

    return (SUCCESS);
}

static status_calc_t ActionHandleRightOperator(calculator_t* calc, const char** token)
{
    char top = 0;
    status_calc_t status = 0;

    assert(NULL != calc);
    assert(NULL != token);
    assert(NULL != *token);

    while (TRUE != IsStackEmpty(calc->operator_stack)) 
    {
        top = *(char*)StackPeek(calc->operator_stack);

        if (g_Priority_table[(unsigned char)**token].priority >= g_Priority_table[(unsigned char)top].priority) 
        {
            break;
        }

        status = ApplyOperator(calc);
        if (SUCCESS != status) 
        {
            return (status);
        }
    }
    
    StackPush(calc->operator_stack, *token);
    
    ++(*token);

    return (SUCCESS);

}

static status_calc_t ActionHandleOpenParen(calculator_t* calc, const char** token)
{
    assert(NULL != calc);
    assert(NULL != token);
    assert(NULL != *token);

    StackPush(calc->operator_stack, *token);
    ++(*token);

    return (SUCCESS);
}

static status_calc_t ActionHandleCloseParen(calculator_t* calc, const char** token)
{
    char curr = 0; 
    status_calc_t status = SUCCESS;

    assert(NULL != calc);
    assert(NULL != token);
    assert(NULL != *token);

    while (TRUE != IsStackEmpty(calc->operator_stack)) 
    {
        curr = *(char*)StackPeek(calc->operator_stack);
        
        if ('(' == curr) 
        {
            StackPop(calc->operator_stack);

            ++(*token);

            return (SUCCESS);
        }

        status = ApplyOperator(calc);
        if (status != SUCCESS)
        {
            return (status);
        }
    }
    
    return (SYNTAX_ERROR);
}

static status_calc_t ActionIgnoreSpace(calculator_t* calc, const char** token)
{
    (void)calc;

    assert(NULL != token);
    assert(NULL != *token);
    
    while (isspace(**token)) 
    {
        ++(*token);
    }

    return (SUCCESS);
}
static status_calc_t ActionHandleError(calculator_t* calc, const char** token)
{
    (void)token;
    (void)calc;
    
    return (SYNTAX_ERROR);
}


