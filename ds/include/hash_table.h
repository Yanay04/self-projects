/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description: hash_table API
 ***********************************************/
#ifndef DS_HASH_TABLE_H
#define DS_HASH_TABLE_H

#include <stddef.h> /* size_t */

typedef struct hash_table hash_table_t;

/*
   Description:
   Hash function provided by the user, used to convert a key into a bucket
   index.

   Return: hash value calculated from the given key.
   Complexity: O(t) time | O(s) space
   t - time complexity of the hash function
   s - space complexity of the hash function

   Args: key, args
*/
typedef size_t (*hash_table_hash_func_t)(const void* key, const void* args);

/*
   Description:
   Match function provided by the user, used to compare two keys.

   Return: 1 if the keys match, 0 otherwise.
   Complexity: O(t) time | O(s) space
   t - time complexity of the match function
   s - space complexity of the match function

   Args: key1, key2
*/
typedef int (*hash_table_is_match_t)(const void* key1, const void* key2);

/*
   Description:
   Action function provided by the user, used in HashTableForEach.

   Return: exit status.
   Complexity: O(t) time | O(s) space
   t - time complexity of the action function
   s - space complexity of the action function
   Args: value, args
*/
typedef int (*hash_table_action_t)(void* data, void* args);

/*
   Description:
   Creates a new hash table with the specified number of buckets.

   Return:
   Reference to the newly created hash table, NULL in case of allocation failure.

   Complexity: O(n) time | O(n) space
   n - number of buckets

   Args:
   capacity - Number of buckets in the hash table.
   is_match - Function used to compare keys.
   hash_func - Hash function used to map keys to buckets.
   args - Optional parameter passed to the hash function.
*/
hash_table_t* HashTableCreate(size_t capacity, hash_table_is_match_t is_match,
                              hash_table_hash_func_t hash_func, void* args);

/*
   Description:
   Destroys the hash table and frees all internal resources.

   Complexity: O(n * m) time | O(1) space
   n - number of buckets
   m - number of elements in a bucket

   Args:
   hash_table - Hash table to destroy.
*/
void HashTableDestroy(hash_table_t* hash_table);

/*
   Description:
   Inserts a new element into the hash table.

   Return:
   0 on success, non-zero on failure.

   Complexity: O(m) time | O(1) space
   m - number of elements in relevant bucket.

   Args:
   hash_table - Target hash table.
   key - Key associated with the value.
   val - Value to insert.

   Special cases:
   Existing keys are updated instead of duplicated.
*/
int HashTableInsert(hash_table_t* hash_table, const void* key, const void* val);

/*
   Description:
   Removes the element associated with the specified key.

   Return:
   0 on success , non-zero on failure.

   Complexity: O(m) time | O(1) space
   m - number of elements in a bucket

   Args:
   hash_table - Target hash table.
   key - Key to remove.
*/
int HashTableRemove(hash_table_t* hash_table, const void* key);

/*
   Description:
   Searches for a value associated with the given key.

   Return:
   Reference to the stored value if found, otherwise NULL.

   Complexity: O(m) time | O(1) space
   m - number of elements in a bucket

   Args:
   hashtable - Target hash table.
   key - Key to search for.
*/
void* HashTableFind(hash_table_t* hashtable, const void* key);

/*
   Description:
   Applies the given action function to every value stored in the hash table.

   Return:
   SUCCESS if all elements were processed.
   Otherwise, returns the first non-zero status returned by the action function.

   Complexity: O(m) time | O(1) space
   m - number of elements in relevant bucket

   Args:
   hash_table - Target hash table.
   action - Function applied to each value.
   args - Optional parameter passed to the action function.
*/
int HashTableForEach(hash_table_t* hash_table, hash_table_action_t action, void* args);

/*
   Description:
   Returns the total number of elements stored in the hash table.

   Return:
   Number of stored elements.

   Complexity: O(n * m) time | O(1) space
   n - number of buckets
   m - number of elements in a bucket

   Args:
   hash_table - Target hash table.
*/
size_t HashTableSize(const hash_table_t* hash_table);

/*
   Description:
   Checks whether the hash table contains any elements.

   Return:
   Non-zero if the table is empty, zero otherwise.

   Complexity: O(n * m) time | O(1) space
   n - number of buckets
   m - number of elements in a bucket

   Args:
   hash_table - Target hash table.
*/
int HashTableIsEmpty(const hash_table_t* hash_table);

/*
   Description:
   Calculates the load factor of the hash table.

   Return:
   Average number of elements per bucket.

   Complexity: O(n * m) time | O(1) space
   n - number of buckets
   m - number of elements in a bucket

   Args:
   hash_table - Target hash table.

   Special cases:
   Returns 0.0 if the table is empty.
*/
double HashTableLoad(const hash_table_t* hash_table);

/*
   Description:
   Calculates the standard deviation of the bucket sizes.
   A lower value indicates a more uniform distribution of elements.

   Return:
   Standard deviation of the bucket occupancy.

   Complexity: O(n * m) time | O(1) space
   n - number of buckets
   m - number of elements in a bucket

   Args:
   hash_table - Target hash table.

   Special cases:
   Returns 0.0 for an empty table.
*/
double HashTableSD(const hash_table_t* hash_table);

#endif /* DS_HASH_TABLE_H */
