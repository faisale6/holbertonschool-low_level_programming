#include "lists.h"

/**
 * insert_dnodeint_at_index - inserts a node at a given index
 * @h: pointer to the head pointer
 * @idx: index where the node should be inserted
 * @n: integer to store in the new node
 *
 * Return: Pointer to the new node, or NULL on failure
 */
dlistint_t *insert_dnodeint_at_index(dlistint_t **h, unsigned int idx, int n)
{
	dlistint_t *current;
	dlistint_t *new;
	unsigned int count = 0;

	if (h == NULL)
	{
		return (NULL);
	}

	current = *h;

	if (idx == 0)
	{
		return (add_dnodeint(h, n));
	}
	while (current != NULL && count < idx - 1)
	{
		current = current->next;
		count++;
	}
	if (current == NULL)
	{
		return (NULL);
	}
	new = malloc(sizeof(dlistint_t));

	if (new == NULL)
	{
		return (NULL);
	}
	new->n = n;
	new->prev = current;
	new->next = current->next;

	if (new->next != NULL)
	{
		new->next->prev = new;
	}
	current->next = new;
	return (new);
}
