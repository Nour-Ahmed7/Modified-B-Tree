#ifndef SPLITINFO_H
#define SPLITINFO_H

struct SplitInfo
{
    int oldNodeIndex;
    int newNodeIndex;

    int leftMaxKey;
    int rightMaxKey;

    int path[64];
    int pathLen;
};

#endif