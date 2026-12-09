#include "hash_tables.h"
#include <stdlib.h>

/**
 * hash_table_delete - Deletes a hash table
 * @ht: Pointer to the hash table
 *
 * Return: Nothing
 */
void hash_table_delete(hash_table_t *ht)
{
	unsigned long int i = 0;
	hash_node_t *current;
	hash_node_t *next;

	if (ht == NULL)
		return;

	while (i < ht->size)
	{
		current = ht->array[i];

		while (current != NULL)
		{
			next = current->next;

			free(current->key);
			free(current->value);
			free(current);

			current = next;
		}
		i++;
	}

	free(ht->array);
	free(ht);
}
