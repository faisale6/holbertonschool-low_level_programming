#include "lists.h"

/**
 * sum_dlistint - calculates the sum of node values
 * @head: pointer to the first node
 *
 * Return: Sum of all node values
 */
int sum_dlistint(dlistint_t *head)
{
	int sum = 0;

	while (head != NULL)
	{
		sum += head->n;
		head = head->next;
	}
	return (sum);
}
