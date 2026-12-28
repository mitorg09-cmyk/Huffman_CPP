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
    uint32_t *_code;
    unsigned char _len;
    unsigned char *_symbol;
};

unsigned char inpBuffer[65536];
unsigned char outBuffer[65536];
revCode reversTable[65536];
point graphSpace[1024] = {};
size_t counTable[256] = {};
uint16_t workingTree[256] = {};
code codeTable[256] = {};
longCode longCodesPerWidth[16] = {};
unsigned char codeTableEffectiveLenth = 0;

//char fName[256] = { 'f','i','l','e','.','t','x','t',0 };
//char outFName[256] = {'o','u','t','f','i','l','e','.','b','i','n',0 };
//char cprsdFName[256] = { 'o','u','t','f','i','l','e','.','b','i','n',0 };
//char dcmprsdFName[256] = { 'd','c','m','p','r','s','d','f','i','l','e','.','t','x','t',0 };

void compress(const char* inpFName, const char* _outFName);
void decompress(const char* IFName, const char* OFName);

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
        codeTableEffectiveLenth++;
    }
}

int main(int argc, char* argv[])
{
    // argv[0] — имя самой программы, поэтому полезных аргументов три: argv[1..3]
    if (argc != 4)
    {
        std::cerr << "Usage: Huffman_CPP <input> <output> <mode: 1-compress, 0-decompress>" << std::endl;
        return 1;
    }

    char *inpName = argv[1];
    char *outName = argv[2];

    bool compressMode;
    if (argv[3][0] == '1')
        compressMode = true;
    else if (argv[3][0] == '0')
        compressMode = false;
    else
    {
        std::cerr << "Mode must be 1 (compress) or 0 (decompress)" << std::endl;
        return 1;
    }

    try
    {
        if (compressMode)
            compress(inpName, outName);
        else
            decompress(inpName, outName);
        /*for (int i = 0; i < 256; i++)
        {
            std::cout << (int)counTable[i] << "        " << (int)codeTable[i]._codeLen << "      " << codeTable[i]._code << "       " << (char)i << std::endl;
        }*/
    }
    catch (const char* msg)
    {
        std::cerr << msg << std::endl;
        return 1;
    }

    return 0;
}

void compress(const char *inpFName, const char *_outFName) // считает частоты, строит двоичное дерево, находит коды, сжимает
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

    if (fwrite(&codeTableEffectiveLenth, 1, 1, outFp) != 1)
    {
        fclose(outFp);
        throw "codeTable serialization failure";
    }
    for (int p = 0; p < 256; p++)
    {
        if (codeTable[p]._codeLen)
        {
            unsigned char ch = (unsigned char)p;
            //std::cout << " char " << ch << std::endl;
            if (fwrite(&(codeTable[p]), sizeof(code), 1, outFp) != 1)
            {
                fclose(outFp);
                throw "codeTable serialization failure";
            }
            if (fwrite(&ch, 1, 1, outFp) != 1)
            {
                fclose(outFp);
                throw "codeTable serialization failure";
            }
        }
    }

    /*if (fwrite(codeTable, sizeof(code), 256, outFp) < 256)
    {
        fclose(outFp);
        throw "codeTable serialization failure";
    }*/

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

    if (fseek(outFp, codeTableEffectiveLenth * 9 + 1, SEEK_SET))
    {
        fclose(outFp);
        throw "fseek error";
    }
    //std::cout << " tot byts before " << totalBytes << std::endl;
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

void decompress(const char *IFName, const char *OFName)
{
    uint64_t totalBytes = 0;
    unsigned char totalFileTailLen = 0;
    unsigned char effectiveLen = 0;

    FILE* fp = fopen(IFName, "rb");
    if (!fp) throw "I fopen error from dcpmrs";

    /*if (fread(codeTable, 8, 256, fp) < 256)
    {
        fclose(fp);
        throw "codeTable read error";
    }*/

    if (fread(&effectiveLen, 1, 1, fp) != 1)
    {
        fclose(fp);
        throw "codeTable read error";
    }
    //std::cout << " effectlen " << (int)effectiveLen << std::endl; //DEBUG

    for (int p = 0; p < effectiveLen; p++)
    {
        code tmpCode = {};
        unsigned char ch = 0;
        if (fread(&tmpCode, sizeof(code), 1, fp) != 1)
        {
            fclose(fp);
            throw "codeTable read error";
        }
        if (fread(&ch, 1, 1, fp) != 1)
        {
            fclose(fp);
            throw "codeTable read error";
        }
        codeTable[ch] = tmpCode;
        //std::cout << " char " << ch << " codelen " << (int)(tmpCode._codeLen) << std::endl;//DEBUG
    }

    /*for (int i = 0; i < 256; i++)
    {
        std::cout << " codelen " << (int)(codeTable[i]._codeLen) << " char is " << (char)i << std::endl;

    }*/

    if (fread(&totalBytes, 8, 1, fp) != 1)
    {
        fclose(fp);
        throw "totalBytes read error";
    }
    //std::cout << " tot byts " << totalBytes << std::endl;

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
                finish = (uint16_t)(c << shift) | (uint16_t)((1 << shift) - 1);
                for (uint32_t ix = c << shift; ix <= finish; ix++) // пройтись по всем 16 значным кодам, префиксом которых является codeTable[i]._code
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

    unsigned char longCodesCount[16] = {};
    for (int i = 0; i < 256; i++)
    {
        if (codeTable[i]._codeLen > 16)
        {
            unsigned char ix = codeTable[i]._codeLen - 17;
            longCodesCount[ix]++;
        }
    }

    for (int i = 0; i < 16; i++)
    {
        if (longCodesCount[i])
        {
            longCodesPerWidth[i]._code = new uint32_t[longCodesCount[i]];
            longCodesPerWidth[i]._symbol = new unsigned char[longCodesCount[i]];
            longCodesPerWidth[i]._len = 0;
        }
    }

    for (int i = 0; i < 256; i++)
    {
        if (codeTable[i]._codeLen > 16)
        {
            unsigned char ix = codeTable[i]._codeLen - 17;

            longCodesPerWidth[ix]._code[longCodesPerWidth[ix]._len] = codeTable[i]._code;
            longCodesPerWidth[ix]._symbol[longCodesPerWidth[ix]._len] = i;
            longCodesPerWidth[ix]._len++;
        }
    }

    FILE* ofp = fopen(OFName, "wb");
    if (!ofp) throw "O fopen error from dcpmrs";

    uint64_t totalBits;
    if (totalFileTailLen > 0) {
        totalBits = (totalBytes - 1) * 8 + totalFileTailLen;
    }
    else {
        totalBits = totalBytes * 8;
    }
    uint32_t charsToWrite = 0;
    size_t bc = fread(inpBuffer, 1, 65536, fp);
    if (!bc)
    {
        fclose(ofp);
        fclose(fp);
        throw "file problem!";
    }
    uint64_t codeBuffer = 0;
    unsigned char k = 0;
    while (totalBits)
    {
        for (int i = 0; (i < bc || !bc) && totalBits > 0;)
        {
            if (k < 32)
            {
                codeBuffer |= ((uint64_t)inpBuffer[i]) << (56 - k);
                codeBuffer |= ((uint64_t)inpBuffer[i + 1]) << (48 - k);
                codeBuffer |= ((uint64_t)inpBuffer[i + 2]) << (40 - k);
                codeBuffer |= ((uint64_t)inpBuffer[i + 3]) << (32 - k);
                k += 32;
                i += 4;
            }

            if (charsToWrite >= 65536) // если буфер заполнен - сливаем в файл
            {
                if (fwrite(outBuffer, 1, 65536, ofp) < 65536)
                {
                    fclose(ofp);
                    fclose(fp);
                    throw "writing error from dcmprs";
                }
                charsToWrite = 0;
            }

            uint16_t revIx = (uint16_t)(codeBuffer >> 48);
            if (reversTable[revIx]._len <= 16)
            {
                if (reversTable[revIx]._len <= 0)
                {
                    fclose(ofp);
                    fclose(fp);
                    throw "corrupt reverse table!";
                }

                outBuffer[charsToWrite] = reversTable[revIx]._symbol;
                //std::cout << reversTable[revIx]._symbol << std::endl; //DEBUG
                charsToWrite++;
                codeBuffer <<= reversTable[revIx]._len;
                k -= reversTable[revIx]._len;
                totalBits -= reversTable[revIx]._len;
            }
            else
            {
                //std::cout << "ERRR " << (int)reversTable[revIx]._len << " ???" << std::endl; //DEBUG
                uint16_t longSuffix = (uint16_t)((codeBuffer & 0x0000ffff00000000) >> 32);
                bool found = 0;
                for (unsigned char n = 0; n < 16; n++)
                {
                    uint32_t tmpCode = (uint32_t)revIx << 16;
                    tmpCode |= longSuffix & ~(65535 >> (n + 1));
                    tmpCode >>= 16 - n - 1;
                    if (longCodesPerWidth[n]._len > 0 && longCodesPerWidth[n]._code)
                    {
                        for (unsigned char j = 0; j < longCodesPerWidth[n]._len; j++)
                        {
                            if (longCodesPerWidth[n]._code[j] == tmpCode)
                            {
                                outBuffer[charsToWrite] = longCodesPerWidth[n]._symbol[j];
                                //std::cout << longCodesPerWidth[n]._symbol[j] << std::endl;
                                charsToWrite++;
                                codeBuffer <<= 16 + n + 1;
                                k -= 16 + n + 1;
                                totalBits -= 16 + n + 1;

                                found = 1;
                                break;
                            }
                        }
                    }

                    if (found) break;
                }
            }
        }

        bc = fread(inpBuffer, 1, 65536, fp);
    }

    //std::cout << "DEBUG: " << charsToWrite << std::endl;
    if (fwrite(outBuffer, 1, charsToWrite, ofp) < charsToWrite) // дописываем буфер в файл
    {
        fclose(ofp);
        fclose(fp);
        throw "writing error";
    }

    //std::cout << "DEBUG: bits = " << totalBits << std::endl;
    //std::cout << "DEBUG: k = " << (int)k << std::endl;

    fclose(ofp);
    fclose(fp);

    //

    for (int i = 0; i < 16; i++)
    {
        delete[] longCodesPerWidth[i]._code;
        delete[] longCodesPerWidth[i]._symbol;
    }
}