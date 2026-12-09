#include "hash_tables.h"
#include <stdlib.h>
#include <string.h>

/**
 * insert_node - inserts a new node into a hash table bucket
 * @ht: pointer to the hash table
 * @index: bucket index
 * @key: key to duplicate
 * @value: value to duplicate
 *
 * Return: 1 on success, 0 on failure
 */
static int insert_node(hash_table_t *ht, unsigned long int index,
		       const char *key, const char *value)
{
	hash_node_t *new;

	new = malloc(sizeof(hash_node_t));
	if (new == NULL)
		return (0);

	new->key = strdup(key);
	if (new->key == NULL)
	{
		free(new);
		return (0);
	}

	new->value = strdup(value);
	if (new->value == NULL)
	{
		free(new->key);
		free(new);
		return (0);
	}

	new->next = ht->array[index];
	ht->array[index] = new;

	return (1);
}

/**
 * hash_table_set - adds or updates a key-value pair
 * @ht: pointer to the hash table
 * @key: key to insert or update
 * @value: value associated with the key
 *
 * Return: 1 on success, 0 on failure
 */
int hash_table_set(hash_table_t *ht, const char *key, const char *value)
{
	unsigned long int index;
	hash_node_t *current;
	char *new_value;

	if (ht == NULL || ht->array == NULL || ht->size == 0)
		return (0);

	if (key == NULL || key[0] == '\0' || value == NULL)
		return (0);

	index = key_index((const unsigned char *)key, ht->size);
	current = ht->array[index];

	while (current != NULL)
	{
		if (strcmp(current->key, key) == 0)
		{
			new_value = strdup(value);
			if (new_value == NULL)
				return (0);

			free(current->value);
			current->value = new_value;
			return (1);
		}
		current = current->next;
	}

	return (insert_node(ht, index, key, value));
}
