
/*
 * Project: IFJ26 compiler
 * File: hashtable.h
 * Description: hash table implementation
 * Authors: Petra Továrková (xtovarp00)
 */

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <stdbool.h>
#include <stddef.h>

typedef struct HashTable HashTable;

/* creates an empty table, returns NULL when out of memory. */
HashTable *ht_create(size_t initial_capacity);

/* frees the table and stored values via free_value. */
void ht_destroy(HashTable **table, void (*free_value)(void *));

/* inserts key and value; false if key exists or allocation fails. */
bool ht_insert(HashTable *table, const char *key, void *value);

/* gets value for key or null if absent. */
void *ht_find(const HashTable *table, const char *key);

#endif
