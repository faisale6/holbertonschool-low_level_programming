#include "hash_tables.h"
#include <stdio.h>

/**
 * hash_table_print - Prints a hash table
 * @ht: Pointer to the hash table
 *
 * Return: Nothing
 */
void hash_table_print(const hash_table_t *ht)
{
	unsigned long int i = 0;
	hash_node_t *current;
	int printed = 0;

	if (ht == NULL)
		return;

	printf("{");

	while (i < ht->size)
	{
		current = ht->array[i];

		while (current != NULL)
		{
			if (printed == 1)
				printf(", ");

			printf("'%s': '%s'", current->key, current->value);
			printed = 1;
			current = current->next;
		}
		i++;
	}
	printf("}\n");
}
