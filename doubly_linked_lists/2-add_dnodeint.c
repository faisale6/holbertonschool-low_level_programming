#include "lists.h"
#include <stdlib.h>

/**
 * add_dnodeint - adds a node at the beginning of a doubly linked list
 * @head: pointer to the head pointer
 * @n: integer to store in the new node
 *
 * Return: Address of new node, or NULL on failure
 */
dlistint_t *add_dnodeint(dlistint_t **head, const int n)
{
	dlistint_t *new;

	new = malloc(sizeof(dlistint_t));

	if (new == NULL)
	{
		return (NULL);
	}

	new->prev = NULL;
	new->n = n;
	new->next = *head;

	if (*head != NULL)
	{
		(*head)->prev = new;
	}
	*head = new;

	return (new);
}
