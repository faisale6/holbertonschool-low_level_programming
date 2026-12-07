#include "lists.h"

/**
 * get_dnodeint_at_index - gets a node at a given index
 * @head: pointer to the first node
 * @index: index of the requested node
 *
 * Return: Pointer to the node, or NULL if it doesn't exist
 */
dlistint_t *get_dnodeint_at_index(dlistint_t *head, unsigned int index)
{
	unsigned int count = 0;

	while (head != NULL)
	{
		if (count == index)
		{
			return (head);
		}
		head = head->next;
		count++;
	}
	return (NULL);
}
