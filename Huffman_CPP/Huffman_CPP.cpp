#include <iostream>
#include <stdio.h>

char fName[256] = { 'f','i','l','e','.','t','x','t',0 };

size_t counTable[256] = {};
unsigned char inpBuffer[65536];
unsigned char outBuffer[65536];

struct point
{

};

int main()
{
    FILE* fp = fopen(fName, "r");
    
    size_t bc = fread(inpBuffer, 1, 65536, fp);
    while (bc)
    {
        for (int i = 0; i < bc; i++)
        {
            counTable[inpBuffer[i]]++;
        }

        bc = fread(inpBuffer, 1, 65536, fp);
    }
    
    
}