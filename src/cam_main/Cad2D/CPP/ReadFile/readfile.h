#ifndef READFILE_H
#define READFILE_H

#include "ReadFile_global.h"

class READFILE_EXPORT ReadFile
{
public:
    int openFile(const wchar_t* filePath, bool lineArcs, double epsilon, int nDefaultUint, double jointTol);
    uint64_t getFileData();
    void saveFile(const wchar_t* filePath, uint64_t entities);
};

#endif // READFILE_H
