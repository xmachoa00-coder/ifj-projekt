/*
 * Project: IFJ26 compiler
 * File: hashtable.c
 * Description: Hash table implementation with separate chaining and dynamic resizing
 * Authors: Petra Továrková (xtovarp00)
 */

#include "hashtable.h"

#include <stdlib.h>
#include <string.h>

/**
 * @brief Single node in a bucket's linked list.
 */
typedef struct HashNode {
  char *key;
  void *value;
  struct HashNode *next;
} HashNode;

/**
 * @brief Internal hash table representation.
 */
struct HashTable {
  HashNode **buckets;
  size_t capacity;
  size_t size;
};

/**
 * @brief Allocates and returns a duplicate of a NUL-terminated string.
 */
static char *copy_string(const char *text) {
  size_t length = strlen(text);
  char *copy = malloc(length + 1);

  if (copy == NULL) {
    return NULL;
  }

  memcpy(copy, text, length + 1);
  return copy;
}

/**
 * @brief Computes djb2 hash value for a string key.
 */
static size_t hash_key(const char *key) {
  size_t hash = 5381;
  int c;

  while ((c = (unsigned char)*key++) != 0) {
    hash = hash * 33 + (size_t)c;
  }

  return hash;
}

/**
 * @brief Maps a string key to a bucket index within table capacity.
 */
static size_t get_index(const HashTable *table, const char *key) {
  return hash_key(key) % table->capacity;
}

/**
 * @brief Doubles the bucket array capacity and rehashes all existing nodes.
 */
static bool ht_resize(HashTable *table) {
  if (table->capacity > ((size_t)-1) / 2) {
    return false;
  }

  size_t new_capacity = table->capacity * 2;
  HashNode **new_buckets = calloc(new_capacity, sizeof(HashNode *));

  if (new_buckets == NULL) {
    return false;
  }

  for (size_t i = 0; i < table->capacity; i++) {
    HashNode *node = table->buckets[i];

    while (node != NULL) {
      HashNode *next = node->next;
      size_t index = hash_key(node->key) % new_capacity;

      node->next = new_buckets[index];
      new_buckets[index] = node;

      node = next;
    }
  }

  free(table->buckets);
  table->buckets = new_buckets;
  table->capacity = new_capacity;

  return true;
}

/**
 * @brief Creates an empty hash table.
 */
HashTable *ht_create(size_t initial_capacity) {
  if (initial_capacity == 0) {
    initial_capacity = 16;
  }

  HashTable *table = malloc(sizeof(HashTable));
  if (table == NULL) {
    return NULL;
  }

  table->buckets = calloc(initial_capacity, sizeof(HashNode *));
  if (table->buckets == NULL) {
    free(table);
    return NULL;
  }

  table->capacity = initial_capacity;
  table->size = 0;

  return table;
}

/**
 * @brief Frees the hash table and all its stored entries.
 */
void ht_destroy(HashTable **table, void (*free_value)(void *)) {
  if (table == NULL || *table == NULL) {
    return;
  }

  for (size_t i = 0; i < (*table)->capacity; i++) {
    HashNode *node = (*table)->buckets[i];

    while (node != NULL) {
      HashNode *next = node->next;
      free(node->key);

      if (free_value != NULL) {
        free_value(node->value);
      }

      free(node);
      node = next;
    }
  }

  free((*table)->buckets);
  free(*table);
  *table = NULL;
}

/**
 * @brief Inserts a new key-value pair and resizes when load factor exceeds 0.75.
 */
bool ht_insert(HashTable *table, const char *key, void *value) {
  if (table == NULL || key == NULL) {
    return false;
  }

  size_t index = get_index(table, key);
  HashNode *node = table->buckets[index];

  /* Check if the key already exists */
  while (node != NULL) {
    if (strcmp(node->key, key) == 0) {
      return false;
    }
    node = node->next;
  }

  /* Allocate and initialize a new node */
  HashNode *new_node = malloc(sizeof(HashNode));
  if (new_node == NULL) {
    return false;
  }

  new_node->key = copy_string(key);
  if (new_node->key == NULL) {
    free(new_node);
    return false;
  }

  new_node->value = value;
  new_node->next = table->buckets[index];

  table->buckets[index] = new_node;
  table->size++;

  /* Resize the table when the load factor exceeds 0.75 */
  if (table->size > table->capacity - table->capacity / 4) {
    if (!ht_resize(table)) {
      /* Roll back the insertion so the table remains consistent */
      table->buckets[index] = new_node->next;
      table->size--;
      free(new_node->key);
      free(new_node);
      return false;
    }
  }

  return true;
}

/**
 * @brief Returns the value associated with the given key, or NULL if absent.
 */
void *ht_find(const HashTable *table, const char *key) {
  if (table == NULL || key == NULL) {
    return NULL;
  }

  size_t index = get_index(table, key);
  HashNode *node = table->buckets[index];

  while (node != NULL) {
    if (strcmp(node->key, key) == 0) {
      return node->value;
    }
    node = node->next;
  }

  return NULL;
}
