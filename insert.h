#ifndef INSERT_H
#define INSERT_H

#include <string>
#include "SplitInfo.h"

using namespace std;

int InsertNewRecordAtIndex(
    string filename,
    int Key,
    int ByteOffset,
    SplitInfo* splitInfo = nullptr
);

#endif