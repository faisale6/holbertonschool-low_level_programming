#include "hash_tables.h"
#include <string.h>

/**
 * hash_table_get - Retrieves the value associated with a key
 * @ht: Pointer to the hash table
 * @key: Key to search for
 *
 * Return: Associated value, or NULL if the key is not found
 */
char *hash_table_get(const hash_table_t *ht, const char *key)
{
	unsigned long int buckpos;
	hash_node_t *current;

	if (ht == NULL || key == NULL || *key == '\0' || ht->size == 0)
		return (NULL);

	buckpos = key_index((const unsigned char *)key, ht->size);
	current = ht->array[buckpos];

	while (current != NULL)
	{
		if (strcmp(key, current->key) == 0)
			return (current->value);

		current = current->next;
	}

	return (NULL);
}
