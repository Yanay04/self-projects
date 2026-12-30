/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <stdio.h>  /* printf */
#include <stdlib.h> /* free */
#include <string.h> /* strcmp */

#include "hash_table.h" /* Hash Table API */

#define GREEN "\033[0;32m"
#define RED "\033[0;31m"
#define RESET "\033[0m"

#define SUCCESS 0
#define FAIL 1

#define EPSILON 0.000001

typedef struct stop_args
{
    size_t call_count;
    size_t stop_after;
    int return_status;
} stop_args_t;

/******************* Test Functions ******************/

static void TestCreateAndEmpty(void);
static void TestInsertFindAndUpdate(void);
static void TestCollisions(void);
static void TestRemove(void);
static void TestForEach(void);
static void TestForEachStop(void);
static void TestLoadAndSD(void);

/******************* Test Helpers ******************/

static size_t FirstCharHash(const void* key, const void* args);
static int IsMatchString(const void* key1, const void* key2);
static int AddToValue(void* value, void* args);
static int StopAction(void* value, void* args);
static int IsDoubleEqual(double num1, double num2);

static void PrintTestResult(const char* test_name, int condition);

/******************* Test Spell checker ******************/

static void TestSpellChecker(void);
static size_t StringHash(const void* key, const void* args);
static int IsMatchString(const void* key1, const void* key2);
static int FreeWord(void* value, void* args);
static char* DuplicateString(const char* string);
static void RemoveNewLine(char* string);

int main(void)
{
    printf("\n========== HASH TABLE TESTS ==========\n\n");

    TestCreateAndEmpty();
    TestInsertFindAndUpdate();
    TestCollisions();
    TestRemove();
    TestForEach();
    TestForEachStop();
    TestLoadAndSD();

    printf("\n========== SPELL CHECKER ==========\n\n");

    TestSpellChecker();

    printf("\n========== END OF TESTS ==========\n\n");

    return (0);
}

/******************* Test Functions ******************/

static void TestCreateAndEmpty(void)
{
    hash_table_t* hash_table = NULL;

    printf("Create and empty tests:\n");

    hash_table = HashTableCreate(5, IsMatchString, FirstCharHash, NULL);

    PrintTestResult("HashTableCreate", NULL != hash_table);

    PrintTestResult("New table size is zero", 0 == HashTableSize(hash_table));

    PrintTestResult("New table is empty", 1 == HashTableIsEmpty(hash_table));

    PrintTestResult("Empty table load is zero", IsDoubleEqual(0.0, HashTableLoad(hash_table)));

    PrintTestResult("Empty table SD is zero", IsDoubleEqual(0.0, HashTableSD(hash_table)));

    HashTableDestroy(hash_table);

    printf("\n");
}

static void TestInsertFindAndUpdate(void)
{
    hash_table_t* hash_table = NULL;
    int value1 = 10;
    int value2 = 20;
    int updated_value = 100;
    int* result = NULL;

    printf("Insert, find and update tests:\n");

    hash_table = HashTableCreate(5, IsMatchString, FirstCharHash, NULL);

    PrintTestResult("Insert first element",
                    SUCCESS == HashTableInsert(hash_table, "apple", &value1));

    PrintTestResult("Insert second element",
                    SUCCESS == HashTableInsert(hash_table, "banana", &value2));

    PrintTestResult("Size after two insertions", 2 == HashTableSize(hash_table));

    PrintTestResult("Table is not empty", 0 == HashTableIsEmpty(hash_table));

    result = (int*) HashTableFind(hash_table, "apple");

    PrintTestResult("Find existing key", NULL != result && 10 == *result);

    result = (int*) HashTableFind(hash_table, "missing");

    PrintTestResult("Find missing key returns NULL", NULL == result);

    PrintTestResult("Update existing key",
                    SUCCESS == HashTableInsert(hash_table, "apple", &updated_value));

    PrintTestResult("Size unchanged after update", 2 == HashTableSize(hash_table));

    result = (int*) HashTableFind(hash_table, "apple");

    PrintTestResult("Updated value was stored", NULL != result && 100 == *result);

    HashTableDestroy(hash_table);

    printf("\n");
}

static void TestCollisions(void)
{
    hash_table_t* hash_table = NULL;
    int value1 = 10;
    int value2 = 20;
    int value3 = 30;
    int* result = NULL;

    /*
       'a', 'f' and 'k' have the same remainder when divided by 5.
       Therefore, all three keys are stored in the same bucket.
    */

    printf("Collision tests:\n");

    hash_table = HashTableCreate(5, IsMatchString, FirstCharHash, NULL);

    HashTableInsert(hash_table, "apple", &value1);
    HashTableInsert(hash_table, "fish", &value2);
    HashTableInsert(hash_table, "king", &value3);

    PrintTestResult("Three colliding elements inserted", 3 == HashTableSize(hash_table));

    result = (int*) HashTableFind(hash_table, "apple");

    PrintTestResult("Find first colliding key", NULL != result && 10 == *result);

    result = (int*) HashTableFind(hash_table, "fish");

    PrintTestResult("Find second colliding key", NULL != result && 20 == *result);

    result = (int*) HashTableFind(hash_table, "king");

    PrintTestResult("Find third colliding key", NULL != result && 30 == *result);

    HashTableDestroy(hash_table);

    printf("\n");
}

static void TestRemove(void)
{
    hash_table_t* hash_table = NULL;
    int value1 = 10;
    int value2 = 20;

    printf("Remove tests:\n");

    hash_table = HashTableCreate(5, IsMatchString, FirstCharHash, NULL);

    HashTableInsert(hash_table, "apple", &value1);
    HashTableInsert(hash_table, "banana", &value2);

    PrintTestResult("Remove existing key", SUCCESS == HashTableRemove(hash_table, "apple"));

    PrintTestResult("Size decreased after remove", 1 == HashTableSize(hash_table));

    PrintTestResult("Removed key cannot be found", NULL == HashTableFind(hash_table, "apple"));

    PrintTestResult("Other key still exists", &value2 == HashTableFind(hash_table, "banana"));

    PrintTestResult("Remove missing key returns failure",
                    FAIL == HashTableRemove(hash_table, "missing"));

    PrintTestResult("Size unchanged after failed remove", 1 == HashTableSize(hash_table));

    PrintTestResult("Remove final element", SUCCESS == HashTableRemove(hash_table, "banana"));

    PrintTestResult("Table is empty after all removals", 1 == HashTableIsEmpty(hash_table));

    HashTableDestroy(hash_table);

    printf("\n");
}

static void TestForEach(void)
{
    hash_table_t* hash_table = NULL;
    int value1 = 10;
    int value2 = 20;
    int value3 = 30;
    int addition = 5;
    int* result = NULL;

    printf("ForEach tests:\n");

    hash_table = HashTableCreate(5, IsMatchString, FirstCharHash, NULL);

    HashTableInsert(hash_table, "apple", &value1);
    HashTableInsert(hash_table, "banana", &value2);
    HashTableInsert(hash_table, "car", &value3);

    PrintTestResult("ForEach returns success",
                    SUCCESS == HashTableForEach(hash_table, AddToValue, &addition));

    result = (int*) HashTableFind(hash_table, "apple");

    PrintTestResult("ForEach changed first value", NULL != result && 15 == *result);

    result = (int*) HashTableFind(hash_table, "banana");

    PrintTestResult("ForEach changed second value", NULL != result && 25 == *result);

    result = (int*) HashTableFind(hash_table, "car");

    PrintTestResult("ForEach changed third value", NULL != result && 35 == *result);

    HashTableDestroy(hash_table);

    printf("\n");
}

static void TestForEachStop(void)
{
    hash_table_t* hash_table = NULL;
    stop_args_t stop_args;
    int value1 = 10;
    int value2 = 20;
    int value3 = 30;
    int status = 0;

    printf("ForEach stop tests:\n");

    hash_table = HashTableCreate(5, IsMatchString, FirstCharHash, NULL);

    HashTableInsert(hash_table, "apple", &value1);
    HashTableInsert(hash_table, "banana", &value2);
    HashTableInsert(hash_table, "car", &value3);

    stop_args.call_count = 0;
    stop_args.stop_after = 2;
    stop_args.return_status = 7;

    status = HashTableForEach(hash_table, StopAction, &stop_args);

    PrintTestResult("ForEach returns action failure status", 7 == status);

    PrintTestResult("ForEach stopped after requested calls", 2 == stop_args.call_count);

    HashTableDestroy(hash_table);

    printf("\n");
}

static void TestLoadAndSD(void)
{
    hash_table_t* hash_table = NULL;
    int values[5] = {10, 20, 30, 40, 50};

    printf("Load and standard deviation tests:\n");

    hash_table = HashTableCreate(5, IsMatchString, FirstCharHash, NULL);

    /*
       ASCII values modulo 5:

       'd' -> bucket 0
       'e' -> bucket 1
       'a' -> bucket 2
       'b' -> bucket 3
       'c' -> bucket 4
    */

    HashTableInsert(hash_table, "dog", &values[0]);
    HashTableInsert(hash_table, "egg", &values[1]);
    HashTableInsert(hash_table, "apple", &values[2]);
    HashTableInsert(hash_table, "banana", &values[3]);
    HashTableInsert(hash_table, "car", &values[4]);

    PrintTestResult("Load is one with five elements and five buckets",
                    IsDoubleEqual(1.0, HashTableLoad(hash_table)));

    PrintTestResult("SD is zero with uniform distribution",
                    IsDoubleEqual(0.0, HashTableSD(hash_table)));

    HashTableDestroy(hash_table);

    hash_table = HashTableCreate(5, IsMatchString, FirstCharHash, NULL);

    /*
       All keys are placed in the same bucket:

       Bucket sizes: 3, 0, 0, 0, 0
       Mean: 0.6
       Standard deviation: 1.2
    */

    HashTableInsert(hash_table, "apple", &values[0]);
    HashTableInsert(hash_table, "fish", &values[1]);
    HashTableInsert(hash_table, "king", &values[2]);

    PrintTestResult("Load with three elements and five buckets is 0.6",
                    IsDoubleEqual(0.6, HashTableLoad(hash_table)));

    PrintTestResult("SD for three elements in one bucket is 1.2",
                    IsDoubleEqual(1.2, HashTableSD(hash_table)));

    HashTableDestroy(hash_table);

    printf("\n");
}

/******************* Test Helpers ******************/

static size_t FirstCharHash(const void* key, const void* args)
{
    const char* string = NULL;

    (void) args;

    string = (const char*) key;

    return ((size_t) string[0]);
}

static int IsMatchString(const void* key1, const void* key2)
{
    const char* string1 = NULL;
    const char* string2 = NULL;

    string1 = (const char*) key1;
    string2 = (const char*) key2;

    return (0 == strcmp(string1, string2));
}

static int AddToValue(void* value, void* args)
{
    int* number = NULL;
    int* addition = NULL;

    number = (int*) value;
    addition = (int*) args;

    *number += *addition;

    return (SUCCESS);
}

static int StopAction(void* value, void* args)
{
    stop_args_t* stop_args = NULL;

    (void) value;

    stop_args = (stop_args_t*) args;

    ++stop_args->call_count;

    if (stop_args->call_count == stop_args->stop_after)
    {
        return (stop_args->return_status);
    }

    return (SUCCESS);
}

static int IsDoubleEqual(double num1, double num2)
{
    double difference = 0.0;

    difference = num1 - num2;

    if (0.0 > difference)
    {
        difference = -difference;
    }

    return (difference < EPSILON);
}

static void PrintTestResult(const char* test_name, int condition)
{
    if (condition)
    {
        printf(GREEN "[PASS]" RESET " %s\n", test_name);
    }
    else
    {
        printf(RED "[FAIL]" RESET " %s\n", test_name);
    }
}

/*****************Spell checker *******************/

static void TestSpellChecker(void)
{
    hash_table_t* hash_table = NULL;
    FILE* dictionary = NULL;
    char buffer[256] = {0};
    char input[256] = {0};
    char* word = NULL;
    size_t words_inserted = 0;
    int status = SUCCESS;

    printf("\n========== SPELL CHECKER ==========\n\n");

    dictionary = fopen("/usr/share/dict/words", "r");
    if (NULL == dictionary)
    {
        printf(RED "[FAIL]" RESET " Could not open dictionary file\n");

        return;
    }

    hash_table = HashTableCreate(100003, IsMatchString, StringHash, NULL);

    if (NULL == hash_table)
    {
        fclose(dictionary);

        printf(RED "[FAIL]" RESET " HashTableCreate failed\n");

        return;
    }

    while (NULL != fgets(buffer, sizeof(buffer), dictionary))
    {
        RemoveNewLine(buffer);

        if ('\0' == buffer[0])
        {
            continue;
        }

        word = DuplicateString(buffer);
        if (NULL == word)
        {
            status = FAIL;
            break;
        }

        status = HashTableInsert(hash_table, word, word);
        if (SUCCESS != status)
        {
            free(word);
            word = NULL;
            break;
        }

        ++words_inserted;
    }

    fclose(dictionary);
    dictionary = NULL;

    if (SUCCESS != status)
    {
        printf(RED "[FAIL]" RESET " Failed while loading dictionary\n");

        HashTableForEach(hash_table, FreeWord, NULL);
        HashTableDestroy(hash_table);

        return;
    }

    printf(GREEN "[PASS]" RESET " Dictionary loaded successfully\n");
    printf("Words inserted: %lu\n", (unsigned long) words_inserted);
    printf("Load factor: %.6f\n", HashTableLoad(hash_table));
    printf("Standard deviation: %.6f\n\n", HashTableSD(hash_table));

    printf("Enter words to check.\n");
    printf("Enter 0 to exit.\n\n");

    while (1)
    {
        printf("Enter text: ");

        if (NULL == fgets(input, sizeof(input), stdin))
        {
            break;
        }

        RemoveNewLine(input);

        if (0 == strcmp(input, "0"))
        {
            break;
        }

        word = strtok(input, " ");

        while (NULL != word)
        {
            if (NULL != HashTableFind(hash_table, word))
            {
                printf("%s - " GREEN "VALID" RESET "\n", word);
            }
            else
            {
                printf("%s - " RED "INVALID" RESET "\n", word);
            }

            word = strtok(NULL, " ");
        }

        printf("\n");
    }

    HashTableForEach(hash_table, FreeWord, NULL);
    HashTableDestroy(hash_table);

    printf("\nSpell checker closed.\n");
}

static size_t StringHash(const void* key, const void* args)
{
    const unsigned char* string = NULL;
    size_t hash = 5381;

    (void) args;

    string = (const unsigned char*) key;

    while ('\0' != *string)
    {
        hash = ((hash << 5) + hash) + *string;
        ++string;
    }

    return (hash);
}

static int FreeWord(void* value, void* args)
{
    (void) args;

    free(value);

    return (SUCCESS);
}

static char* DuplicateString(const char* string)
{
    char* copy = NULL;
    size_t length = 0;

    length = strlen(string);

    copy = (char*) malloc(length + 1);
    if (NULL == copy)
    {
        return (NULL);
    }

    strcpy(copy, string);

    return (copy);
}

static void RemoveNewLine(char* string)
{
    size_t length = 0;

    length = strlen(string);

    if (0 < length && '\n' == string[length - 1])
    {
        string[length - 1] = '\0';
        --length;
    }

    if (0 < length && '\r' == string[length - 1])
    {
        string[length - 1] = '\0';
    }
}