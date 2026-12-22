#include<iostream>
#include"Search.h"
using namespace std;

int FindLeafPath(string filename,int key,int path[],int& pathLen)
{
    pathLen = 0;
    int curr = 1;
    while(curr != -1){
        Node node = ReadNode(filename, curr);
        int status = node.values[0];

        if(status ==-1){
            return -1;}
        if(pathLen >= 64){
            return -1;
        }
        path[pathLen] = curr;
        pathLen++;
        if(status == 0){
            return curr;}
        int nextNode = -1;
        for(int i =1;i+1<11;i+=2)
        {
          int keyn = node.values[i];
            int child = node.values[i+1];

            if (keyn == -1 ||child==-1)
            {
                break;
            }
            nextNode = child;
            if (key<=keyn)
            {
                break;
            }
        }
        curr = nextNode;
    }
    return -1;
}

int SearchARecord(string filename, int RecordID)
{
    int path[64];
    int pathLen = 0;

    int leafIndex = FindLeafPath(filename,RecordID,path,pathLen);
    if (leafIndex == -1)
    {
        return -1;
    }
    Node leaf = ReadNode(filename,leafIndex);
    if (leaf.values[0] !=0)
    {
        return -1;
    }

    for (int i =1;i+1<11;i+=2)
    {
        int k = leaf.values[i];
        int offset = leaf.values[i+1];

        if (k==-1)
        {
            break;
        }
        if (k==RecordID)
        {
            return offset;
        }
    }
    return -1;
}
