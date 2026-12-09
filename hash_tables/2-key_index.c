#include "hash_tables.h"

/**
 * key_index - gets the array index for a key
 * @key: key to hash
 * @size: size of the hash table array
 *
 * Return: Index where the key should be stored
 */
unsigned long int key_index(const unsigned char *key, unsigned long int size)
{
    unsigned long int hash = hash_djb2(key);

    if (size == 0)
    {
        return (0);
    }

    return (hash % size);
}