/*
 * FILE         : Project.c
 * PROJECT      : Data Structures - Group/Individual Project
 * PROGRAMMER   : Kiet Ngo
 * FIRST VERSION: 2026-12-11
 * DESCRIPTION  : Courier Parcel Management System
 *              : Loads a couriers.txt file that has comma separated records and inserts it into a 127 bucket hash table.
 *              : Displays an interactive menu where the user can search and see details of each parcels by country, lightest, heaviest, cheapest, most expensive parcels etc...
 *              : If user chooses 6 to exit, Free all allocated memory on exit.
 */

#pragma warning (disable:4996)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#define HASH_SIZE 127 // hash table can only have a size of 127
#define MAX_COUNTRY_LEN 20 // country name can only have a max of 20 characters
#define LINE_BUF_SIZE 256

// structs
typedef struct ParcelNode {
    char* Destination;
    int Weight;
    float Valuation;
    struct ParcelNode* LeftChild;
    struct ParcelNode* RightChild;
} ParcelNode;

// Function Prototypes
unsigned long Djb2Hash(const char* str);
ParcelNode* InitializeParcelNode(const char* destination, int weight, float valuation);
ParcelNode* InsertParcelIntoBST(ParcelNode* parent, const char* destination, int weight, float valuation);
void PrintParcelDetails(const ParcelNode* node);
void PrintMenu();
void InsertParcelIntoHashTable(ParcelNode* hashTable[HASH_SIZE], const char* destination, int weight, float valuation);
void LoadCourierFromFile(const char* filename, ParcelNode* hashTable[HASH_SIZE]);
void TrimLine(char* str);
int HasAnyRecords(ParcelNode* const hashTable[HASH_SIZE]);
ParcelNode* SearchCountryNode(ParcelNode* const hashTable[HASH_SIZE], const char* country);
void PrintParcelInOrder(ParcelNode* root);
void PrintParcelsByWeight(ParcelNode* root, int weightEntered, bool higher);
void CalculateCountryTotals(ParcelNode* root, int* count, long* totalWeight, double* totalValuation);
void SearchValuationDetails(ParcelNode* root, ParcelNode** cheapest, ParcelNode** expensive);
void SearchWeightDetails(ParcelNode* root, ParcelNode** lightest, ParcelNode** heaviest);
void FreeParcelBST(ParcelNode* root);
void FreeHashTable(ParcelNode* hashTable[HASH_SIZE]);

// METHOD       : Djb2Hash()
// DESCRIPTION  : Generates a unique hash value of each record for a null terminated string using the Djb2 algorithm  
// PARAMETERS   : 
// 	    const char* str :   Pointer to the input null terminated string
// RETURNS      : returns unsigned long - the computed hash value
unsigned long Djb2Hash(const char* str)
{
    unsigned long hash = 5381;
    int c;

    while ((c = (unsigned char)*str++) != 0) 
    {
        hash = ((hash << 5) + hash) + (unsigned long)c; /* hash * 33 + c */
    }
    return hash;
}

// METHOD       : InitializeParcelNode()
// DESCRIPTION  : Allocates and initializes a new ParcelNode with parcel data and null child pointers.
//              : Exit and display error if memory allocation fails
// PARAMETERS   : 
// 	    const char* destination : Pointer to the null terminated destination string to be copied into the node
//      int weight              : Weight of the parcel
//      float valuation         : value of the parcel
// RETURNS      : returns pointer to the newly allocated and initialized ParcelNode OR exits the program if memory allocation fails
ParcelNode* InitializeParcelNode(const char* destination, int weight, float valuation)
{
    // allocating memory for node
    ParcelNode* node = (ParcelNode*)malloc(sizeof(ParcelNode));
    // safe check. if allocation fails or is out of memory, display error and exit
    if (node == NULL) {
        printf("No Memory!");
        exit(EXIT_FAILURE);
    }

    // allocates memory by calculating the length of destination and adds 1 for the null terminator
    node->Destination = (char*)malloc(strlen(destination) + 1);
    // safe check. if allocation fails or is out of memory, display error and exit
    if (node->Destination == NULL) {
        printf("No Memory!");
        exit(EXIT_FAILURE);
    }
    // copies characters from destination into the newly allocated node buffer
    strcpy(node->Destination, destination);

    // Assign the weight and valuation
    node->Weight = weight;
    node->Valuation = valuation;
    // Initialize the left and right child pointers to NULL
    node->LeftChild = NULL;
    node->RightChild = NULL;
    return node;
}

// METHOD       : InsertParcelIntoBST()
// DESCRIPTION  : Inserts a new parcel into the binary search tree ordered by weight
// PARAMETERS   : 
// 	    const char* destination : Pointer to the null terminated destination string for the new parcel
//      int weight              : Weight of the parcel used in the binary search tree order
//      float valuation         : value of the parcel
// RETURNS      : returns pointer to the root node of the updated subtrees
ParcelNode* InsertParcelIntoBST(ParcelNode* parent, const char* destination, int weight, float valuation)
{
    // If parent is null, this means your tree is empty, create a new node and treat it as root
    if (parent == NULL) 
    {
        return InitializeParcelNode(destination, weight, valuation);
    }
    // if parcel weight is less than the current nodes weight, it belongs to the left subtree
    if (weight < parent->Weight) 
    {
        parent->LeftChild = InsertParcelIntoBST(parent->LeftChild, destination, weight, valuation);
    }
    // else if parcel weight is more than the current nodes weight, it belongs to the right subtree
    else if (weight > parent->Weight)
    {
        parent->RightChild = InsertParcelIntoBST(parent->RightChild, destination, weight, valuation);
    }
    return parent;
}

// METHOD       : PrintParcelDetails()
// DESCRIPTION  : Print/display a parcel's nodes details: destination, weight in grams, and valuation
// PARAMETERS   : 
// 	    ParcelNode* node    : Pointer to the parcel's node to print. If node is NULL, print node is empty and does nothing
// RETURNS      : returns nothing because void
void PrintParcelDetails(const ParcelNode* node)
{
    // if node is empty, print node is empty and do nothing
    if (node == NULL)
    {
        printf("Node is empty\n");
        return;
    }
    // print parcel's node details
    printf("Destination: %s | Weight: %d g | Valuation: $%.2f\n", node->Destination, node->Weight, node->Valuation);
}

// METHOD       : PrintMenu()
// DESCRIPTION  : Print/displays menu options to user to pick
// RETURNS      : returns nothing because void
void PrintMenu()
{
    printf("\n------------------ Courier Parcel Manager ------------------\n");
    printf("1. Enter country name and display all the parcels details\n");
    printf("2. Enter country and weight pair\n");
    printf("3. Display the total parcel load and valuation for the country\n");
    printf("4. Enter country name and display cheapest and most expensive parcel\n");
    printf("5. Enter country name and display lightest and heaviest parcel\n");
    printf("6. Exit the application\n");
    printf("Choice: ");
}

// METHOD       : InsertParcelIntoHashTable()
// DESCRIPTION  : Computes a hash bucket index from the parcel destination
//              : Inserts a parcel record into the BST at that bucket
// PARAMETERS   : 
// 	    ParcelNode* hashTable[HASH_SIZE]    : array of BST root pointers
//      const char* destination             : destination string used as the hash and sort key
//      int weight                          : weight of the parcel
//      float valuation                     : value of the parcel
// RETURNS      : returns nothing because void
void InsertParcelIntoHashTable(ParcelNode* hashTable[HASH_SIZE], const char* destination, int weight, float valuation)
{
    // checks if hashtable and destination is NULL or has a null terminator at index 0
    if (hashTable == NULL || destination == NULL || destination[0] == '\0')
    {
        return;
    }

    // calls Djb2Hash() to hash the destination and take the remainder
    int index = Djb2Hash(destination) % HASH_SIZE;
    // inserts the parcel into the BST at hashTable[index] and updates buckets root pointer
    hashTable[index] = InsertParcelIntoBST(hashTable[index], destination, weight, valuation);
}

// METHOD       : TrimLine()
// DESCRIPTION  : Removes trailing \n\r from lines
// PARAMETERS   : 
// 	    char* str   : pointer to null terminated character string
// RETURNS      : returns nothing because void
void TrimLine(char* str)
{
    // gets the current length of str
    size_t len = strlen(str);
    
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r'))
    {
        // overwrite the trailing \n\r with \0
        // basically moving the null terminator backwards to shorten the string
        str[--len] = '\0';
    }
}

// METHOD       : LoadCourierFromFile()
// DESCRIPTION  : Reads the comma separated records from a file
//              : Validates and parses each row and inserts into a hash table
// PARAMETERS   : 
// 	    const char* fileName                :   filename/path to the file containing the parcel records
//      ParcelNode* hashTable[HASH_SIZE]    :   hash table array of the bucket heads
// RETURNS      : returns nothing because void
void LoadCourierFromFile(const char* fileName, ParcelNode* hashTable[HASH_SIZE])
{
    FILE* fp = fopen(fileName, "r");
    char line[LINE_BUF_SIZE];
    //char destination[MAX_COUNTRY_LEN + 1];

    // if fp is empty, than display error message
    if (fp == NULL)
    {
        printf("Error opening file\n");
        return;
    }

    // Read up to sizeof line or until the end of file
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char country[MAX_COUNTRY_LEN + 1];
        int weight = 0;
        float valuation = 0.0f;
        char* comma1; // first comma separating the country and weight
        char* comma2; // second comma separating the weight and valuation
        size_t countryLen;

        // Call Trimline to remove \n\r characters
        TrimLine(line);
        // skip blank lines and null terminators
        if (line[0] == '\0')
        {
            continue;
        }
        // finds the first comma and overwrites it with \0
        comma1 = strchr(line, ',');
        if (comma1 == NULL)
        {
            continue;
        }
        *comma1 = '\0';

        // finds the second comma and overwrites it with \0
        comma2 = strchr(comma1 + 1, ',');
        if (comma2 == NULL)
        {
            continue;
        }
        *comma2 = '\0';

        countryLen = strlen(line);
        // Checks if countryLen is not empty OR is greater than MAX_COUNTRY_LEN which is 20
        if (countryLen == 0 || countryLen > MAX_COUNTRY_LEN)
        {
            continue;
        }
        // copies the validated country string into the country buffer
        strcpy(country, line);

        // Uses atoi and atof to parse the strings into actual usable ints and float/doubles
        weight = atoi(comma1 + 1);
        valuation = (float)atof(comma2 + 1);
        // inserts the parsed record into the hashTable
        InsertParcelIntoHashTable(hashTable, country, weight, valuation);
    }
    // close the file
    fclose(fp);
}

// METHOD       : SearchCountryNode()
// DESCRIPTION  : Searches and returns the root parcel node for the country/destination in a fixed size hash table
// PARAMETERS   : 
//      ParcelNode* hashTable[HASH_SIZE]    :   hash table array of the bucket heads
//      const char* country                 :   the country/destination name to search
// RETURNS      : returns pointer to root ParcelNode if found at the hashed bucket, otherwise return NULL
ParcelNode* SearchCountryNode(ParcelNode* const hashTable[HASH_SIZE], const char* country)
{
    // calls Djb2Hash() to hash the destination and take the remainder
    unsigned long index = Djb2Hash(country) % HASH_SIZE;
    // reads the ParcelNode stored at the hashTable[index]
    ParcelNode* root = hashTable[index];

    // If root is NULL (bucket is empty) or destination doesn't match country, than return NULL
    if (root == NULL || strcmp(root->Destination, country) != 0)
    {
        return NULL;
    }
    // Return the matching ParcelNode where destination = country
    return root;
}

// METHOD       : PrintParcelInOrder()
// DESCRIPTION  : Traverse a binary tree of parcel nodes in order from left child, current node, right child
//              : Than print the details of each parcel
// PARAMETERS   : 
//      ParcelNode* root    :   Pointer to the current root node of the subtree being traversed
// RETURNS      : returns nothing because void
void PrintParcelInOrder(ParcelNode* root)
{
    // checks if current node pointer is NULL
    if (root == NULL)
    {
        return;
    }
    // Traverses the left child first
    PrintParcelInOrder(root->LeftChild);
    // Displays the information stored in the current ParcelNode
    PrintParcelDetails(root);
    // Traverses thew right child next after the current node
    PrintParcelInOrder(root->RightChild);
}

// METHOD       : PrintParcelsByWeight()
// DESCRIPTION  : Traverse a binary tree of parcel nodes in order from left child, current node, right child
//              : Than print the details of each parcel whose weight is either higher or lower than the weight entered
// PARAMETERS   : 
//      ParcelNode* root    :   Pointer to the current root node of the subtree being traversed
//      int weightEntered   :   The weight entered by the user to compare with
//      bool higher         :   Boolean flag to determine if a weight is higher or lower than the entered weight
//                          :   True to print parcels heavier than weightEntered, false to print parcels lighter than the weightEntered
// RETURNS      : returns nothing because void
void PrintParcelsByWeight(ParcelNode* root, int weightEntered, bool higher)
{
    // checks if current node pointer is NULL
    if (root == NULL)
    {
        return;
    }

    // Checks the left child first and compares the weight to the weightEntered to determine if its higher or lower
    PrintParcelsByWeight(root->LeftChild, weightEntered, higher);

    // if higher is true, root weight has to be higher than weightEntered
    // if higher is false, root weight has to be lower than weightEntered
    if (higher ? (root->Weight > weightEntered) : (root->Weight < weightEntered))
    {
        PrintParcelDetails(root);
    }
    // Than checks the right child and compares the weight to the weightEntered to determine if its higher or lower
    PrintParcelsByWeight(root->RightChild, weightEntered, higher);
}

// METHOD       : CalculateCountryTotals()
// DESCRIPTION  : Traverse a binary tree of parcel nodes in order from left child, current node, right child
//              : Than calculate the totalWeight and totalValuation of parcel nodes in that countrys BST
// PARAMETERS   : 
//      ParcelNode* root        :   Pointer to the current root node of the subtree
//      int* count              :   Pointer to the running total count of parcel nodes in that countrys BST
//      long* totalWeight       :   Pointer to the running total weight across the parcels
//      double* totalValuation  :   Pointer to the runnning total valuation across the parcels
// RETURNS      : returns nothing because void
void CalculateCountryTotals(ParcelNode* root, int* count, long* totalWeight, double* totalValuation)
{
    // checks if current node pointer is NULL
    if (root == NULL)
    {
        return;
    }

    // Calculate the left child tree first 
    CalculateCountryTotals(root->LeftChild, count, totalWeight, totalValuation);
    // Increment count to calculate the total number of parcel nodes in that countrys BST
    (*count)++;
    // add the weight of the node to the totalWeight
    *totalWeight += root->Weight;
    // add the valuation of the node to the totalValuation
    *totalValuation += (double)root->Valuation;
    // Than calculate the right child tree
    CalculateCountryTotals(root->RightChild, count, totalWeight, totalValuation);
}

// METHOD       : SearchValuationDetails()
// DESCRIPTION  : Traverse a binary tree of parcel nodes in order from left child, current node, right child
//              : Than search for the nodes with the lowest (cheapest) and highest (most expensive) valuations
// PARAMETERS   : 
//      ParcelNode* root        :   Pointer to the current root node of the subtree
//      ParcelNode** cheapest   :   Pointer to the updated point of the node with the lowest (cheapest) valuation found so far
//      parcelNode** expensive  :   Pointer to the updated point of the node with the highest (expensive) valuation found so far
// RETURNS      : returns nothing because void
void SearchValuationDetails(ParcelNode* root, ParcelNode** cheapest, ParcelNode** expensive)
{
    // checks if current node pointer is NULL
    if (root == NULL)
    {
        return;
    }

    // Search the left child tree first 
    SearchValuationDetails(root->LeftChild, cheapest, expensive);
    // Check if cheapest is set yet or if the current node's valuation is less than the current cheapest's nodes valuation
    if (*cheapest == NULL || root->Valuation < (*cheapest)->Valuation)
    {
        // update the cheapest pointer so it points to root
        *cheapest = root;
    }
    // Check if expensive is set yet or if the current node's valuation is more than the current most expensives nodes valuation
    if (*expensive == NULL || root->Valuation > (*expensive)->Valuation)
    {
        // update the expensive pointer so it points to root
        *expensive = root;
    }
    // Than search the right child tree
    SearchValuationDetails(root->RightChild, cheapest, expensive);
}

// METHOD       : SearchWeightDetails()
// DESCRIPTION  : Traverse a binary tree of parcel nodes in order from left child, current node, right child
//              : Than search for the nodes with the lighest and heaviest weight
// PARAMETERS   : 
//      ParcelNode* root        :   Pointer to the current root node of the subtree
//      ParcelNode** lightest   :   Pointer to the updated point of the node with the lightest weight found so far
//      parcelNode** heaviest   :   Pointer to the updated point of the node with the heaviest weight found so far
// RETURNS      : returns nothing because void
void SearchWeightDetails(ParcelNode* root, ParcelNode** lightest, ParcelNode** heaviest)
{
    // checks if current node pointer is NULL
    if (root == NULL)
    {
        return;
    }

    // Search the left child tree first
    SearchWeightDetails(root->LeftChild, lightest, heaviest);
    // Check if lighest is set yet or if the current node's weight is less than the current lightest nodes weight
    if (*lightest == NULL || root->Weight < (*lightest)->Weight)
    {
        // update the lighest pointer so it points to root
        *lightest = root;
    }
    // Check if heaviest is set yet or if the current node's weight is more than the current heaviest nodes weight
    if (*heaviest == NULL || root->Weight > (*heaviest)->Weight)
    {
        // update the heaviest pointer so it points to root
        *heaviest = root;
    }
    // Than search the right child tree
    SearchWeightDetails(root->RightChild, lightest, heaviest);
}

// METHOD       : FreeParcelBST
// DESCRIPTION  : Frees all nodes in parcel BST
// PARAMETERS   : 
//      ParcelNode* root        :   Pointer to the current root node of the subtree
// RETURNS      : returns nothing because void
void FreeParcelBST(ParcelNode* root)
{
    // checks if current node pointer is NULL
    if (root == NULL)
    {
        return;
    }

    // frees the left child subtree
    FreeParcelBST(root->LeftChild);
    // frees the right child subtree
    FreeParcelBST(root->RightChild);
    // frees the dynamically allocated destination memory stored inside the current ParcelNode before freeing the node itself
    free(root->Destination);
    // frees the current ParcelNode
    free(root);
}

// METHOD       : FreeHashTable
// DESCRIPTION  : Loop through each bucket in the hash table of the BST
//              : Frees each buckets tree using FreeParcelBST and then set each bucket to NULL
// PARAMETERS   :
//      ParcelNode* hashTable[HASH_SIZE]    :   array of bucket pointers to ParcelNode BST
// RETURNS      : returns nothing because void
void FreeHashTable(ParcelNode* hashTable[HASH_SIZE])
{
    // Loop through each bucket in the hash table and free the linked list in that bucket
    for (int i = 0; i < HASH_SIZE; i++)
    {
        // Calls FreeParcelBST() to free all nodes on bucket and destination strings
        FreeParcelBST(hashTable[i]);
        // set buckets to null after freeing it so it no longer points to freed memory
        hashTable[i] = NULL;
    }
}

// METHOD       : HasAnyRecords()
// DESCRIPTION  : Checks if the hash table of the ParcelNode pointer contains at least one record or a non empty bucket
// PARAMETERS   : 
//      ParcelNode* hashTable[HASH_SIZE]    :   hash table array of the bucket heads
// RETURNS      : returns 1 if there is a record, 0 if all buckets are null
int HasAnyRecords(ParcelNode* const hashTable[HASH_SIZE])
{
    // checks every bucket index from 0 up to HASH_SIZE
    for (int i = 0; i < HASH_SIZE; i++)
    {
        // if there are any records, return 1
        if (hashTable[i] != NULL)
        {
            return 1;
        }
    }
    // all buckets are null so return 0
    return 0;
}

// Note: Copied from previous submitted assignments
// METHOD       : ReadInputString() 
// DESCRIPTION  : Reads user input and gets rid of trailing \n from fgets
//              : buffer will point to char array where text will be stored
//              : size is the maximum number of characters the buffer can hold
// RETURNS      : returns 0 or nothing because void
void ReadInputString(char* buffer, int size)
{
    // Note: basically the code from Assignment 1 copy pasted
    // read user input and ensures its valid or not empty
    if (fgets(buffer, size, stdin) == NULL)
    {
        buffer[0] = '\0';
        return;
    }
    size_t length = strlen(buffer); // calculates the length of the string currently stored inside buffer and saves into length variable
    // checks if string is not empty and if the last character read is \n, if its true than replace the trailing \n with a \0
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
    }
    else
    {
        // Clears out remaining characters inside stdin until it reachs a \n or end of file
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    // From GetString() example demo, gets rid of trailing \n from fgets
    //buffer[strcspn(buffer, "\n")] = '\0';

}

// METHOD       : PromptCountry
// DESCRIPTION  : Prompts the user to enter country name, reads the input and validates it through the buffer and checks that its not empty
// PARAMETERS   :
//      char* buffer    :   destination/country buffer that stores the country string
//      int size        :   The maximum size of the buffer in bytes including the null terminator
// RETURNS      : returns true if country is valid, false if its invalid or its empty
bool PromptCountry(char* buffer, int size)
{
    // get user input for country
    printf("\nCountry: ");
    // validate the user input using ReadInputString()
    ReadInputString(buffer, size);
    // if buffer is empty (just a null terminator), display error and return false
    if (buffer[0] == '\0')
    {
        printf("Invalid country.\n");
        return false;
    }
    // otherwise country is valid and return true
    return true;
}

int main(void)
{
    ParcelNode* hashTable[HASH_SIZE] = { NULL }; // Initialize all buckets in the hash table to NULL
    int menuOption = 0;

    // Load the courier.txt file 
    LoadCourierFromFile("couriers.txt", hashTable);

    // Calls HasAnyRecords to see if there are any records. 
    // If there is none, display message saying there are no records
    if (!HasAnyRecords(hashTable))
    {
        printf("No records loaded.\n");
        return 1;
    }

    // Run while menuOption is not 6 (exit)
    do
    {
        char searchDestBuffer[MAX_COUNTRY_LEN + 1]; // 20 + 1
        ParcelNode* root;
        ParcelNode* cheapest = NULL;
        ParcelNode* expensive = NULL;
        ParcelNode* lightest = NULL;
        ParcelNode* heaviest = NULL;
        int weight = 0;
        int count = 0;
        long totalWeight = 0;
        double totalValuation = 0;
        char answer[10]; // will take higher/lower input from the user

        PrintMenu();
        scanf("%d", &menuOption); // get menu option input from user
        while (getchar() != '\n'); // clear input buffer
        
        switch (menuOption)
        {
        case 1:
            // Calls PromptCountry to prompt the user to enter country name, reads the input and validates it through the buffer and checks that its not empty
            if (!PromptCountry(searchDestBuffer, (int)sizeof(searchDestBuffer)))
            {
                break;
            }
            //printf("Country: ");
            //// Read the user input for the destination/country to search for
            //// If fgets() returns NULL, that means there is an error or reaches the end of file, so we break out of the loop
            //if (fgets(searchDestBuffer, sizeof(searchDestBuffer), stdin) == NULL)
            //{
            //    break;
            //}
            //// Removes new line and return characters from the input
            //searchDestBuffer[strcspn(searchDestBuffer, "\r\n")] = '\0';

            // Call SearchCountryNode to search for the country node
            root = SearchCountryNode(hashTable, searchDestBuffer);
            // If root is NULL, display error saying country was not found
            if (root == NULL)
            {
                printf("Country not found.\n");
            }
            // Calls PrintParcelInOrder() to display all parcel details in order for the specified country
            else
            {
                PrintParcelInOrder(root);
            }
            break;
        case 2:
            // Calls PromptCountry to prompt the user to enter country name, reads the input and validates it through the buffer and checks that its not empty
            if (!PromptCountry(searchDestBuffer, (int)sizeof(searchDestBuffer)))
            {
                break;
            }
            /*printf("Country: ");
            ReadInputString(searchDestBuffer, sizeof(searchDestBuffer));
            if (searchDestBuffer[0] == '\0')
            {
                printf("Invalid country input.\n");
                break;
            }*/
            // Read the user input for the destination/country to search for
            // If fgets() returns NULL, that means there is an error or reaches the end of file, so we break out of the loop
            //if (fgets(searchDestBuffer, sizeof(searchDestBuffer), stdin) == NULL)
            //{
            //    menuOption = 6;
            //    break;
            //}

            //// Removes new line and return characters from the input
            //searchDestBuffer[strcspn(searchDestBuffer, "\r\n")] = '\0';

            printf("Weight: ");
            scanf("%d", &weight); // get weight input from user
            while (getchar() != '\n'); // clear input buffer
            // Validating weight: should be a positive number
            if (weight == 0 || weight < 0)
            {
                printf("Invalid Weight entered\n");
                break;
            }

            printf("Display higher or lower parcels? (h/l): ");
            scanf("%s", &answer); // get answer input from user
            while (getchar() != '\n'); // clear input buffer

            // Call SearchCountryNode to search for the country node
            root = SearchCountryNode(hashTable, searchDestBuffer);
            // If root is NULL, display error saying country was not found
            if (root == NULL)
            {
                printf("Country not found.\n");
            }
            // else convert answer to lower case and check if its == h
            else if (tolower((unsigned char)answer[0]) == 'h')
            {
                // Calls PrintParcelsByWeight() to print all parcels with weights higher than weight entered
                PrintParcelsByWeight(root, weight, true);
            }
            // else convert answer to lower case and check if its == l
            else if (tolower((unsigned char)answer[0]) == 'l')
            {
                // Calls PrintParcelsByWeight() to print all parcels with weights lower than weight entered
                PrintParcelsByWeight(root, weight, false);
            }
            else
            {
                printf("Invalid input.\n");
            }
            break;
        case 3:
            // Calls PromptCountry to prompt the user to enter country name, reads the input and validates it through the buffer and checks that its not empty
            if (!PromptCountry(searchDestBuffer, (int)sizeof(searchDestBuffer)))
            {
                break;
            }

            // Call SearchCountryNode to search for the country node
            root = SearchCountryNode(hashTable, searchDestBuffer);
            // If root is NULL, display error saying country was not found
            if (root == NULL)
            {
                printf("Country not found.\n");
            }
            else
            {
                // Call CalculateCountryTotals() to get the calculations
                CalculateCountryTotals(root, &count, &totalWeight, &totalValuation);
                // Display the calculated data
                printf("Parcels: %d | Total Weight: %ld g | Total Valuation: $%.2f\n", count, totalWeight, totalValuation);
            }
            break;
        case 4:
            // Calls PromptCountry to prompt the user to enter country name, reads the input and validates it through the buffer and checks that its not empty
            if (!PromptCountry(searchDestBuffer, (int)sizeof(searchDestBuffer)))
            {
                break;
            }

            // Call SearchCountryNode to search for the country node
            root = SearchCountryNode(hashTable, searchDestBuffer);
            // If root is NULL, display error saying country was not found
            if (root == NULL)
            {
                printf("Country not found.\n");
            }
            else
            {
                // Calls SearchValuationDetails() to find the cheapest and most expensive valuations
                SearchValuationDetails(root, &cheapest, &expensive);
                // If cheapest and expensive isn't empty, display the cheapest and most expensive parcels
                if (cheapest != NULL && expensive != NULL)
                {
                    // Display cheapest parcel
                    printf("Cheapest: ");
                    PrintParcelDetails(cheapest);
                    // Display most expensive parcel
                    printf("Most Expensive: ");
                    PrintParcelDetails(expensive);
                }
            }
            break;
        case 5:
            // Calls PromptCountry to prompt the user to enter country name, reads the input and validates it through the buffer and checks that its not empty
            if (!PromptCountry(searchDestBuffer, (int)sizeof(searchDestBuffer)))
            {
                break;
            }

            // Call SearchCountryNode to search for the country node
            root = SearchCountryNode(hashTable, searchDestBuffer);
            // If root is NULL, display error saying country was not found
            if (root == NULL)
            {
                printf("Country not found.\n");
            }
            else
            {
                // Calls SearchWeightDetails() to lightest and heaviest weights
                SearchWeightDetails(root, &lightest, &heaviest);
                // If lightest and heaviest weight isn't empty, display the lightest and heaviest parcels
                if (lightest != NULL && heaviest != NULL)
                {
                    // Display lightest parcel
                    printf("Lightest: ");
                    PrintParcelDetails(lightest);
                    // display heaviest parcel
                    printf("Heaviest: ");
                    PrintParcelDetails(heaviest);
                }
            }
            break;
        case 6:
            printf("6. Exiting Application\n");
            //FreeHashTable(hashTable);
            break;
        default:
            printf("Invalid choice! Please select an option between 1-6\n");
        }
    } while (menuOption != 6);

    // Freeing hash table
    FreeHashTable(hashTable);
    return 0;
}