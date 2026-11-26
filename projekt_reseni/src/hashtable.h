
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

/**
 * @brief Opaque hash table structure.
 */
typedef struct HashTable HashTable;

/**
 * @brief Creates an empty hash table with the given initial bucket count.
 */
HashTable *ht_create(size_t initial_capacity);

/**
 * @brief Frees the hash table, all stored keys, and values via free_value.
 */
void ht_destroy(HashTable **table, void (*free_value)(void *));

/**
 * @brief Inserts a key-value pair; returns false if key exists or allocation fails.
 */
bool ht_insert(HashTable *table, const char *key, void *value);

/**
 * @brief Looks up and returns the value for a key, or NULL if not found.
 */
void *ht_find(const HashTable *table, const char *key);

#endif
