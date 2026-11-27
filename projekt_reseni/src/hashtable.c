/*
 * Project: IFJ26 compiler
 * File: hashtable.c
 * Description: Hash table with open addressing
 * Authors: Petra Továrková (xtovarp00)
 */

#include "hashtable.h"

#include <stdlib.h>
#include <string.h>

/**
- @brief State of a slot in the hash table.
 */
typedef enum { SLOT_EMPTY, SLOT_OCCUPIED, SLOT_DELETED } SlotState;

/**
- @brief Single entry in the hash table array.
 */
typedef struct {
  char *key;
  void *value;
  SlotState state;
} HashItem;

/**
- @brief Internal hash table representation.
 */
struct HashTable {
  HashItem *items;
  size_t capacity;
  size_t size;
};

/**
- @brief Duplicates a NUL-terminated string.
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
- @brief Computes djb2 hash for a key.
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
- @brief Maps a key to a slot index.
 */
static size_t get_index(const HashTable *table, const char *key) {
  return hash_key(key) % table->capacity;
}

/**
- @brief Doubles table capacity and rehashes all items.
 */
static bool ht_resize(HashTable *table) {
  if (table->capacity > ((size_t)-1) / 2) {
    return false;
  }

  size_t new_capacity = table->capacity * 2;
  HashItem *new_items = calloc(new_capacity, sizeof(HashItem));

  if (new_items == NULL) {
    return false;
  }

  for (size_t i = 0; i < table->capacity; i++) {
    if (table->items[i].state == SLOT_OCCUPIED) {
      size_t index = hash_key(table->items[i].key) % new_capacity;

      while (new_items[index].state == SLOT_OCCUPIED) {
        index = (index + 1) % new_capacity;
      }

      new_items[index].key = table->items[i].key;
      new_items[index].value = table->items[i].value;
      new_items[index].state = SLOT_OCCUPIED;
    }
  }

  free(table->items);
  table->items = new_items;
  table->capacity = new_capacity;

  return true;
}

/**
- @brief Creates an empty hash table.
 */
HashTable *ht_create(size_t initial_capacity) {
  if (initial_capacity == 0) {
    initial_capacity = 16;
  }

  HashTable *table = malloc(sizeof(HashTable));
  if (table == NULL) {
    return NULL;
  }

  // calloc sets all slot states to SLOT_EMPTY
  table->items = calloc(initial_capacity, sizeof(HashItem));
  if (table->items == NULL) {
    free(table);
    return NULL;
  }

  table->capacity = initial_capacity;
  table->size = 0;

  return table;
}

/**
- @brief Frees the hash table and all stored entries.
 */
void ht_destroy(HashTable **table, void (*free_value)(void *)) {
  if (table == NULL || *table == NULL) {
    return;
  }

  for (size_t i = 0; i < (*table)->capacity; i++) {
    if ((*table)->items[i].state == SLOT_OCCUPIED) {
      free((*table)->items[i].key);

      if (free_value != NULL) {
        free_value((*table)->items[i].value);
      }
    }
  }

  free((*table)->items);
  free(*table);
  *table = NULL;
}

/**
- @brief Inserts a key-value pair into the table.
 */
bool ht_insert(HashTable *table, const char *key, void *value) {
  if (table == NULL || key == NULL) {
    return false;
  }

  // Resize when load factor exceeds 0.75
  if (table->size + 1 > table->capacity - table->capacity / 4) {
    if (!ht_resize(table)) {
      return false;
    }
  }

  size_t index = get_index(table, key);
  size_t first_deleted = table->capacity;

  for (size_t i = 0; i < table->capacity; i++) {
    size_t current = (index + i) % table->capacity;

    if (table->items[current].state == SLOT_OCCUPIED) {
      if (strcmp(table->items[current].key, key) == 0) {
        return false;
      }
    } else if (table->items[current].state == SLOT_DELETED) {
      if (first_deleted == table->capacity) {
        first_deleted = current;
      }
    } else {
      size_t target =
          (first_deleted != table->capacity) ? first_deleted : current;
      char *key_copy = copy_string(key);

      if (key_copy == NULL) {
        return false;
      }

      table->items[target].key = key_copy;
      table->items[target].value = value;
      table->items[target].state = SLOT_OCCUPIED;
      table->size++;
      return true;
    }
  }

  if (first_deleted != table->capacity) {
    char *key_copy = copy_string(key);

    if (key_copy == NULL) {
      return false;
    }

    table->items[first_deleted].key = key_copy;
    table->items[first_deleted].value = value;
    table->items[first_deleted].state = SLOT_OCCUPIED;
    table->size++;
    return true;
  }

  return false;
}

/**
- @brief Returns the value for a key, or NULL if not found.
 */
void *ht_find(const HashTable *table, const char *key) {
  if (table == NULL || key == NULL) {
    return NULL;
  }

  size_t index = get_index(table, key);

  for (size_t i = 0; i < table->capacity; i++) {
    size_t current = (index + i) % table->capacity;

    if (table->items[current].state == SLOT_EMPTY) {
      return NULL;
    }

    if (table->items[current].state == SLOT_OCCUPIED &&
        strcmp(table->items[current].key, key) == 0) {
      return table->items[current].value;
    }
  }

  return NULL;
}
