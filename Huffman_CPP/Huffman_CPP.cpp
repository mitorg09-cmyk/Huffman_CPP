#include <iostream>
#include <stdio.h>

char fName[256] = { 'f','i','l','e','.','t','x','t',0 };

unsigned char inpBuffer[65536];
unsigned char outBuffer[65536];

int main()
{
    FILE* fp = fopen(fName, "r");
    
    size_t bc = fread();
    
    
}