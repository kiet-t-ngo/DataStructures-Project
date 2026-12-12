/*
 * FILE         : Project.c
 * PROJECT      : Data Structures - Group/Individual Project
 * PROGRAMMER   : Kiet Ngo
 * FIRST VERSION: 2026-12-11
 * DESCRIPTION  : 
 */

#pragma warning (disable:4996)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define HASH_SIZE 127 // hash table can only have a size of 127
#define MAX_COUNTRY_LEN 20 // country name can only have a max of 20 characters

// structs
typedef struct ParcelNode {
    char* Destination;
    int Weight;
    float Valuation;
    struct ParcelNode* LeftChild;
    struct ParcelNode* RightChild;
} ParcelNode;

static unsigned long Djb2Hash(const char* str) 
{
    unsigned long hash = 5381;
    int c;

    while ((c = (unsigned char)*str++) != 0) 
    {
        hash = ((hash << 5) + hash) + (unsigned long)c; /* hash * 33 + c */
    }
    return hash;
}

int main(void)
{
    return 0;
}