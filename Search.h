#ifndef A2_SEARCH_H
#define A2_SEARCH_H

#include<string>
#include"FileOperations.h"

using namespace std;

int FindLeafPath(string filename,int key,int path[],int& pathLen);
int SearchARecord(string filename, int RecordID);

#endif //A2_SEARCH_H
