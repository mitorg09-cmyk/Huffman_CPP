#define _CRT_SECURE_NO_WARNINGS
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

struct revCode
{
    unsigned char _symbol;
    unsigned char _len;
};

struct longCode
{
    uint32_t _zeroCode;
    uint32_t _oneCode;
};

unsigned char inpBuffer[65536];
unsigned char outBuffer[65536];
revCode reversTable[65536];
point graphSpace[1024] = {};
size_t counTable[256] = {};
uint16_t workingTree[256] = {};
code codeTable[256] = {};
longCode longCodesPerWidth[16] = {};

char fName[256] = { 'f','i','l','e','.','t','x','t',0 };
char outFName[256] = {'o','u','t','f','i','l','e','.','b','i','n',0 };
char cprsdFName[256] = { 'o','u','t','f','i','l','e','.','b','i','n',0 };
char dcmprsdFName[256] = { 'd','c','m','p','r','s','d','f','i','l','e','.','t','x','t',0 };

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
    try
    {
        compress(fName, outFName);
    }
    catch (const char *msg)
    {
        std::cerr << msg << std::endl;
        return 1;
    }
}

void compress(char* inpFName, char* _outFName) // считает частоты, строит двоичное дерево, находит коды, сжимает
{
    FILE* fp = fopen(inpFName, "rb");

    if (!fp) throw "fopen error";

    size_t bc = fread(inpBuffer, 1, 65536, fp);
    while (bc)
    {
        for (int i = 0; i < bc; i++)
        {
            counTable[inpBuffer[i]]++;
        }

        bc = fread(inpBuffer, 1, 65536, fp);
    }

    fclose(fp); // закрываем для безопасности

    uint16_t treeLen = 0;
    for (int i = 0; i < 256; i++) // инициализируем рабочий массив листьями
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

    while (treeLen > 1) // строим дерево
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

        graphSpace[treeCount] = point(); // объединение вершин в новую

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

        workingTree[curMin1] = treeCount; // добавляем новую вершину в рабочий массив

        for (int i = curMin2 + 1; i < treeLen; i++) // удаляем лишнюю вершину из рабочего массива
        {
            workingTree[i - 1] = workingTree[i];
        }

        treeLen--;
        treeCount++;
    }

    if (treeCount > 1)
    {
        rec(graphSpace[workingTree[0]].leftPoint, 0, 0, 0); // строим коды, обходя дерево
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

    FILE* outFp = fopen(_outFName, "wb");
    if (!outFp) throw "out fopen error";

    if (fwrite(codeTable, sizeof(code), 256, outFp) < 256)
    {
        fclose(outFp);
        throw "codeTable serialization failure";
    }

    if (fseek(outFp, 9, SEEK_CUR)) // резерв 8 байт на длину файла в байтах и 1 байт на длину хвоста в битах
    {
        fclose(outFp);
        throw "fseek error";
    }

    fp = fopen(inpFName, "rb");
    if (!fp) throw "fopen error";

    uint64_t totalBytes = 0;
    uint32_t bytesToWrite = 0;
    unsigned char tailLen = 0;

    bc = fread(inpBuffer, 1, 65536, fp);
    uint64_t codeBuffer = 0;
    while (bc)
    {
        for (int i = 0; i < bc; i++)
        {
            tailLen += codeTable[inpBuffer[i]]._codeLen;
            codeBuffer |= ((uint64_t)codeTable[inpBuffer[i]]._code << (64 - tailLen));

            if (bytesToWrite >= 65536) // если буфер заполнен - сливаем в файл
            {
                if (fwrite(outBuffer, 1, 65536, outFp) < 65536)
                {
                    fclose(outFp);
                    fclose(fp);
                    throw "writing error";
                }

                totalBytes += bytesToWrite;
                bytesToWrite = 0;
            }

            if (tailLen >= 32) // если набралось 4 полных байта кодов - пишем в буфер
            {
                tailLen -= 32;

                uint32_t temp = (uint32_t)(codeBuffer >> 32);

                outBuffer[bytesToWrite++] = (temp >> 24) & 0xFF;
                outBuffer[bytesToWrite++] = (temp >> 16) & 0xFF;
                outBuffer[bytesToWrite++] = (temp >> 8) & 0xFF;
                outBuffer[bytesToWrite++] = temp & 0xFF;

                codeBuffer <<= 32;
            }
        }

        bc = fread(inpBuffer, 1, 65536, fp);
    }

    if (fwrite(outBuffer, 1, bytesToWrite, outFp) < bytesToWrite) // дописываем буфер в файл
    {
        fclose(outFp);
        fclose(fp);
        throw "writing error";
    }

    totalBytes += bytesToWrite;

    unsigned char fileTailLen = tailLen % 8;
    unsigned char lastBytes = tailLen / 8;
    unsigned char totalTailBytes = lastBytes + (fileTailLen ? 1 : 0);

    for (int i = 0; i < totalTailBytes; i++) // дописываем codeBuffer в файл
    {
        unsigned char byte = (codeBuffer >> (56 - i * 8)) & 0xFF;

        if (fwrite(&byte, 1, 1, outFp) < 1)
        {
            fclose(outFp);
            fclose(fp);
            throw "writing error";
        }
    }

    totalBytes += totalTailBytes;

    if (fseek(outFp, 256 * 8, SEEK_SET))
    {
        fclose(outFp);
        throw "fseek error";
    }
    if (fwrite(&totalBytes, 8, 1, outFp) < 1)
    {
        fclose(outFp);
        fclose(fp);
        throw "writing error";
    }
    if (fwrite(&fileTailLen, 1, 1, outFp) < 1)
    {
        fclose(outFp);
        fclose(fp);
        throw "writing error";
    }

    fclose(fp);
    fclose(outFp);
}

void decompress(char *IFName, char *OFName)
{
    uint64_t totalBytes = 0;
    unsigned char totalFileTailLen = 0;

    FILE* fp = fopen(IFName, "rb");
    if (!fp) throw "fopen error from dcpmrs";

    if (fread(codeTable, 8, 256, fp) < 256)
    {
        fclose(fp);
        throw "codeTable read error";
    }

    if (fread(&totalBytes, 8, 1, fp) != 1)
    {
        fclose(fp);
        throw "totalBytes read error";
    }

    if (fread(&totalFileTailLen, 1, 1, fp) != 1)
    {
        fclose(fp);
        throw "totalFileTailLen read error";
    }

    unsigned char cl = 0;
    uint32_t c = 0;
    char shift = 0;
    uint16_t finish = 0;
    for (int i = 0; i < 256; i++) // заполняем reversTable (65536 элементов)
    {
        if (codeTable[i]._codeLen > 0)
        {
            cl = codeTable[i]._codeLen;
            c = codeTable[i]._code;
            shift = 16 - cl;

            if (shift >= 0)
            {
                finish = (c << shift) | ((1 << shift) - 1);
                for (uint16_t ix = c << shift; ix <= finish; ix++) // пройтись по всем 16 значным кодам, префиксом которых является codeTable[i]._code
                {
                    reversTable[ix]._len = codeTable[i]._codeLen; // byte
                    reversTable[ix]._symbol = i; // byte
                }
            }
            else
            {
                uint16_t ix = c >> (-shift);
                reversTable[ix]._len = codeTable[i]._codeLen /* >16 */; // byte
                reversTable[ix]._symbol = i; // byte
            }
        }
    }

    //todo: заполнить longCodesPerWidth
}