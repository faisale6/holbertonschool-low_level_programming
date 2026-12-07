#include "lists.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/**
 * dlistint_len - return the number of elements in a linked list
 * @h: pointer to the head of the doubly linked list
 *
 * Return: number of nodes
 */
size_t dlistint_len(const dlistint_t *h)
{
	size_t count = 0;

	while (h != NULL)
	{
		count++;
		h = h->next;
	}
	return (count);
}
