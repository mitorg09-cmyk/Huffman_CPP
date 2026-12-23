#include <iostream>
#include <stdio.h>

struct point
{
    size_t frequency;
    uint16_t leftPoint;
    uint16_t rightPoint;
    unsigned char symbol;
    uint16_t isLeaf;
};

struct code
{
    uint32_t _code;
    unsigned char _codeLen;
};

unsigned char inpBuffer[65536];
unsigned char outBuffer[65536];
point graphSpace[1024] = {};
size_t counTable[256] = {};
uint16_t workingTree[256] = {};
code codeTable[256] = {};

char fName[256] = { 'f','i','l','e','.','t','x','t',0 };

void rec(uint16_t point, uint32_t cod, unsigned char codeLen, bool l_r)
{
    if (point >= 1024)
    {
        throw "rec error: incorrect point index";
    }

    cod <<= 1;
    codeLen++;

    if (l_r)
    {
        cod |= 1;
    }
    if (!graphSpace[point].isLeaf)
    {
        rec(graphSpace[point].leftPoint, cod, codeLen, 0);
        rec(graphSpace[point].rightPoint, cod, codeLen, 1);
    }
    else
    {
        codeTable[graphSpace[point].symbol]._code = cod;
        codeTable[graphSpace[point].symbol]._codeLen = codeLen;
    }
}

int main()
{
    FILE* fp = fopen(fName, "rb");

    if (fp == nullptr) throw "fopen error";
    
    size_t bc = fread(inpBuffer, 1, 65536, fp);
    while (bc)
    {
        for (int i = 0; i < bc; i++)
        {
            counTable[inpBuffer[i]]++;
        }

        bc = fread(inpBuffer, 1, 65536, fp);
    }

    fclose(fp);
    
    uint16_t treeLen = 0;
    for (int i = 0; i < 256; i++)
    {
        if (counTable[i] > 0)
        {
            graphSpace[treeLen] = point();
            graphSpace[treeLen].isLeaf = 1;
            graphSpace[treeLen].symbol = i;
            graphSpace[treeLen].frequency = counTable[i];

            workingTree[treeLen] = treeLen;

            treeLen++;
        }
    }

    uint16_t treeCount = treeLen;

    while (treeLen > 1)
    {
        unsigned char curMin1 = 0;
        unsigned char curMin2 = 1;

        for (int i = 1; i < treeLen; i++) // Поиск пары минимальных за один проход
        {
            if (graphSpace[workingTree[curMin1]].frequency > graphSpace[workingTree[i]].frequency)
            {
                curMin2 = curMin1;
                curMin1 = i;
            }
            else if (graphSpace[workingTree[curMin2]].frequency > graphSpace[workingTree[i]].frequency)
            {
                curMin2 = i;
            }
        }

        graphSpace[treeCount] = point();

        graphSpace[treeCount].isLeaf = 0;
        graphSpace[treeCount].frequency = graphSpace[workingTree[curMin1]].frequency + graphSpace[workingTree[curMin2]].frequency;
        graphSpace[treeCount].leftPoint = workingTree[curMin1];
        graphSpace[treeCount].rightPoint = workingTree[curMin2];

        if (curMin1 > curMin2)
        {
            unsigned char tmp = curMin2;
            curMin2 = curMin1;
            curMin1 = tmp;
        }

        workingTree[curMin1] = treeCount;

        for (int i = curMin2 + 1; i < treeLen; i++)
        {
            workingTree[i - 1] = workingTree[i];
        }

        treeLen--;
        treeCount++;
    }

    if (treeCount > 1)
    {
        rec(graphSpace[workingTree[0]].leftPoint, 0, 0, 0);
        rec(graphSpace[workingTree[0]].rightPoint, 0, 0, 1);
    }
    else if (treeCount == 1)
    {
        codeTable[graphSpace[0].symbol]._code = 1;
        codeTable[graphSpace[0].symbol]._codeLen = 1;
    }
    else if (treeCount == 0)
    {
        throw "empty file!";
    }


}