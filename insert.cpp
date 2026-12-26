
#include <iostream>
#include "insert.h"
#include "FileOperations.h"
#include "Search.h"
#include "SplitInfo.h"
#include "NonLeafSplit.h"
#include "Redistribution.h"

using namespace std;

int CountFreeNodes(string filename)
{
    Node header = ReadNode(filename, 0);
    int current = header.values[1];
    int count = 0;

    while (current != -1 && count < 100)
    {
        Node node = ReadNode(filename, current);
        current = node.values[1];
        count++;
    }

    return count;
}

int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset, SplitInfo *splitInfo)
{
    SplitInfo localSplitInfo;
    if (splitInfo == nullptr)
        splitInfo = &localSplitInfo;

    Node root = ReadNode(filename, 1);

    // First insertion
    if (root.values[0] == -1)
    {
        int allocated = AllocateNode(filename);

        if (allocated != 1)
            return -1;

        for (int i = 0; i < 11; i++)
            root.values[i] = -1;

        root.values[0] = 0;
        root.values[1] = Key;
        root.values[2] = ByteOffset;

        WriteNode(filename, 1, root);
        return 1;
    }

    // Check duplicate key
    if (SearchARecord(filename, Key) != -1)
        return -1;

    // Find the correct leaf
    int path[64];
    int pathLen = 0;

    int leafIndex = FindLeafPath(filename, Key, path, pathLen);

    if (leafIndex == -1)
        return -1;

    Node leaf = ReadNode(filename, leafIndex);

    // Find first empty pair
    int emptyPos = -1;

    for (int i = 1; i < 11; i += 2)
    {
        if (leaf.values[i] == -1)
        {
            emptyPos = i;
            break;
        }
    }

    // Normal insertion
    if (emptyPos != -1)
    {
        int insertPos = 1;

        while (insertPos < emptyPos &&
               leaf.values[insertPos] < Key)
        {
            insertPos += 2;
        }

        for (int i = emptyPos; i > insertPos; i -= 2)
        {
            leaf.values[i] = leaf.values[i - 2];
            leaf.values[i + 1] = leaf.values[i - 1];
        }

        leaf.values[insertPos] = Key;
        leaf.values[insertPos + 1] = ByteOffset;

        WriteNode(filename, leafIndex, leaf);

        // The leaf maximum may have changed; keep parent separators in sync.
        if (leafIndex != 1)
        {
            int newMaxKey = -1;
            for (int i = 1; i < 11; i += 2)
            {
                if (leaf.values[i] == -1)
                    break;
                newMaxKey = leaf.values[i];
            }

            if (updateAncestors(filename, path, pathLen - 1,
                                leafIndex, newMaxKey) != 1)
                return -1;
        }

        return leafIndex;
    }

    // Leaf is full. Try redistribution before splitting.
    if (TryRedistributeLeaf(filename, leafIndex, Key, ByteOffset,
                           path, pathLen))
    {
        int resultPath[64];
        int resultPathLen = 0;
        int insertedLeaf = FindLeafPath(filename, Key,
                                        resultPath, resultPathLen);
        if (insertedLeaf == -1)
            return leafIndex;
        return insertedLeaf;
    }

    // Non-Root Leaf Split
    if (leafIndex != 1)
    {
        // We need one free node
        if (CountFreeNodes(filename) < 1)
            return -1;

        // Collect existing keys and the new key
        int keys[6];
        int offsets[6];

        for (int i = 0; i < 5; i++)
        {
            keys[i] = leaf.values[1 + i * 2];
            offsets[i] = leaf.values[2 + i * 2];
        }

        keys[5] = Key;
        offsets[5] = ByteOffset;

        // Sort keys and their corresponding offsets
        for (int i = 0; i < 6; i++)
        {
            for (int j = i + 1; j < 6; j++)
            {
                if (keys[i] > keys[j])
                {
                    int tempKey = keys[i];
                    keys[i] = keys[j];
                    keys[j] = tempKey;

                    int tempOffset = offsets[i];
                    offsets[i] = offsets[j];
                    offsets[j] = tempOffset;
                }
            }
        }

        // Allocate a new node
        int newNodeIndex = AllocateNode(filename);

        if (newNodeIndex == -1)
            return -1;

        Node newNode;

        // Initialize the new node
        for (int i = 0; i < 11; i++)
            newNode.values[i] = -1;

        newNode.values[0] = 0;

        // Keep the first three pairs in the old node
        for (int i = 0; i < 3; i++)
        {
            leaf.values[1 + i * 2] = keys[i];
            leaf.values[2 + i * 2] = offsets[i];
        }

        // Clear the remaining positions in the old node
        for (int i = 7; i < 11; i++)
            leaf.values[i] = -1;

        // Put the last three pairs in the new node
        for (int i = 0; i < 3; i++)
        {
            newNode.values[1 + i * 2] = keys[i + 3];
            newNode.values[2 + i * 2] = offsets[i + 3];
        }

        // Save both nodes
        WriteNode(filename, leafIndex, leaf);
        WriteNode(filename, newNodeIndex, newNode);

        // Fill SplitInfo for Member 4
        splitInfo->oldNodeIndex = leafIndex;
        splitInfo->newNodeIndex = newNodeIndex;

        splitInfo->leftMaxKey = keys[2];
        splitInfo->rightMaxKey = keys[5];

        splitInfo->pathLen = pathLen;

        for (int i = 0; i < pathLen; i++)
        {
            splitInfo->path[i] = path[i];
        }

        // Update the parent with the new separator and the new right child.
        if (insertIntoParent(filename, splitInfo->path,
                             splitInfo->pathLen - 1,
                             splitInfo->oldNodeIndex,
                             splitInfo->leftMaxKey,
                             splitInfo->rightMaxKey,
                             splitInfo->newNodeIndex) != 1)
            return -1;

        // Return the leaf where the new key was inserted
        if (Key <= keys[2])
            return leafIndex;

        return newNodeIndex;
    }

    // Root Leaf Split continues below

    // We need two free nodes for Root Leaf Split
    if (CountFreeNodes(filename) < 2)
        return -1;

    // Collect the five existing pairs and the new pair
    int keys[6];
    int offsets[6];

    for (int i = 0; i < 5; i++)
    {
        keys[i] = leaf.values[1 + i * 2];
        offsets[i] = leaf.values[2 + i * 2];
    }

    keys[5] = Key;
    offsets[5] = ByteOffset;

    // Sort keys and their corresponding offsets
    for (int i = 0; i < 6; i++)
    {
        for (int j = i + 1; j < 6; j++)
        {
            if (keys[i] > keys[j])
            {
                int tempKey = keys[i];
                keys[i] = keys[j];
                keys[j] = tempKey;

                int tempOffset = offsets[i];
                offsets[i] = offsets[j];
                offsets[j] = tempOffset;
            }
        }
    }

    // Allocate two new leaf nodes
    int leftIndex = AllocateNode(filename);
    int rightIndex = AllocateNode(filename);

    if (leftIndex != 2 || rightIndex != 3)
        return -1;

    Node leftNode;
    Node rightNode;
    Node newRoot;

    // Initialize all nodes
    for (int i = 0; i < 11; i++)
    {
        leftNode.values[i] = -1;
        rightNode.values[i] = -1;
        newRoot.values[i] = -1;
    }

    // Both children are leaf nodes
    leftNode.values[0] = 0;
    rightNode.values[0] = 0;

    // Put first three pairs in the left node
    for (int i = 0; i < 3; i++)
    {
        leftNode.values[1 + i * 2] = keys[i];
        leftNode.values[2 + i * 2] = offsets[i];
    }

    // Put last three pairs in the right node
    for (int i = 0; i < 3; i++)
    {
        rightNode.values[1 + i * 2] = keys[i + 3];
        rightNode.values[2 + i * 2] = offsets[i + 3];
    }

    // Convert Node 1 into a non-leaf root
    newRoot.values[0] = 1;

    newRoot.values[1] = keys[2];
    newRoot.values[2] = leftIndex;

    newRoot.values[3] = keys[5];
    newRoot.values[4] = rightIndex;

    // Save all nodes
    WriteNode(filename, leftIndex, leftNode);
    WriteNode(filename, rightIndex, rightNode);
    WriteNode(filename, 1, newRoot);

    // Return the leaf where the new key was inserted
    if (Key <= keys[2])
        return leftIndex;
    return rightIndex;
}
