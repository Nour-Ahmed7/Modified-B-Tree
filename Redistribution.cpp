#include <algorithm>
#include <iostream>
#include "Redistribution.h"
#include "FileOperations.h"
#include "Node.h"
#include "NonLeafSplit.h"
using namespace std;

class KeyOffset {
public:
    int key;
    int offset;
};

static bool pairLess(const KeyOffset& left, const KeyOffset& right) {
    return left.key < right.key;
}

int countPairs(Node node) {
    int count = 0;
    for (int i = 1; i < 11; i += 2) {
        if (node.values[i] == -1) break;
        count++;
    }
    return count;
}

int getMaxKey(Node node) {
    int count = countPairs(node);
    if (count == 0) return -1;
    return node.values[1 + (count - 1) * 2];
}

void setLeafPairs(Node& node, KeyOffset pairs[], int count) {
    for (int i = 1; i < 11; i++) node.values[i] = -1;
    for (int i = 0; i < count; i++) {
        node.values[1 + i * 2] = pairs[i].key;
        node.values[2 + i * 2] = pairs[i].offset;
    }
}

bool insert_into_nonFull_Leaf(string filename, int leafIndex, int Key, int ByteOffset) {
    Node leaf = ReadNode(filename, leafIndex);
    if (leaf.values[0] != 0) return false;
    int emptyPos = -1;
    for (int i = 1; i < 11; i += 2) {
        if (leaf.values[i] == -1) {
            emptyPos = i;
            break;
        }
    }
    if (emptyPos == -1) return false;
    int insertPos = 1;

    while (insertPos < emptyPos && leaf.values[insertPos] < Key) {
        insertPos += 2;
    }
    for (int i = emptyPos; i > insertPos; i -= 2) {
        leaf.values[i] = leaf.values[i - 2];
        leaf.values[i + 1] = leaf.values[i - 1];
    }

    leaf.values[insertPos] = Key;
    leaf.values[insertPos + 1] = ByteOffset;
    WriteNode(filename, leafIndex, leaf);

    return true;
}

// Tries to avoid a leaf split when leafIndex is full by moving one key
// to an adjacent sibling that still has an empty slot. The parent (and
// any affected ancestors) separator keys are updated afterwards.
bool TryRedistributeLeaf(string filename, int leafIndex, int Key, int ByteOffset,
                         int path[], int pathLen) {
    if (path == NULL || pathLen < 2 || path[0] != 1 ||
        path[pathLen - 1] != leafIndex) {
        return false;
    }

    Node leaf = ReadNode(filename, leafIndex);
    if (leaf.values[0] != 0 || countPairs(leaf) != 5) {
        return false;
    }

    int parentIndex = path[pathLen - 2];
    Node parent = ReadNode(filename, parentIndex);
    if (parent.values[0] != 1) {
        return false;
    }

    int parentCount = countPairs(parent);
    int position = -1;
    for (int i = 0; i < parentCount; i++) {
        if (parent.values[2 + i * 2] == leafIndex) {
            position = i;
            break;
        }
    }
    if (position == -1) {
        return false;
    }

    KeyOffset targetWithNew[6];
    for (int i = 0; i < 5; i++) {
        targetWithNew[i].key = leaf.values[1 + i * 2];
        targetWithNew[i].offset = leaf.values[2 + i * 2];
    }
    targetWithNew[5].key = Key;
    targetWithNew[5].offset = ByteOffset;
    sort(targetWithNew, targetWithNew + 6, pairLess);

    // Prefer the left sibling when it has space.
    if (position > 0) {
        int leftIndex = parent.values[2 + (position - 1) * 2];
        Node left = ReadNode(filename, leftIndex);
        if (left.values[0] == 0) {
            int leftCount = countPairs(left);
            if (leftCount < 5) {
                KeyOffset combined[10];
                int total = 0;
                for (int i = 0; i < leftCount; i++) {
                    combined[total].key = left.values[1 + i * 2];
                    combined[total].offset = left.values[2 + i * 2];
                    total++;
                }
                for (int i = 0; i < 6; i++) {
                    combined[total++] = targetWithNew[i];
                }
                sort(combined, combined + total, pairLess);

                int leftNewCount = leftCount + 1;
                setLeafPairs(left, combined, leftNewCount);
                setLeafPairs(leaf, combined + leftNewCount, 5);

                int leftMaxKey = getMaxKey(left);
                int targetMaxKey = getMaxKey(leaf);

                WriteNode(filename, leftIndex, left);
                WriteNode(filename, leafIndex, leaf);

                if (updateAncestors(filename, path, pathLen - 1, leftIndex,
                                    leftMaxKey) != 1) {
                    return false;
                }
                if (updateAncestors(filename, path, pathLen - 1, leafIndex,
                                    targetMaxKey) != 1) {
                    return false;
                }
                return true;
            }
        }
    }

    // Otherwise try the right sibling.
    if (position + 1 < parentCount) {
        int rightIndex = parent.values[2 + (position + 1) * 2];
        Node right = ReadNode(filename, rightIndex);
        if (right.values[0] == 0) {
            int rightCount = countPairs(right);
            if (rightCount < 5) {
                KeyOffset combined[10];
                int total = 0;
                for (int i = 0; i < 6; i++) {
                    combined[total++] = targetWithNew[i];
                }
                for (int i = 0; i < rightCount; i++) {
                    combined[total].key = right.values[1 + i * 2];
                    combined[total].offset = right.values[2 + i * 2];
                    total++;
                }
                sort(combined, combined + total, pairLess);

                setLeafPairs(leaf, combined, 5);
                setLeafPairs(right, combined + 5, rightCount + 1);

                int targetMaxKey = getMaxKey(leaf);
                int rightMaxKey = getMaxKey(right);

                WriteNode(filename, leafIndex, leaf);
                WriteNode(filename, rightIndex, right);

                if (updateAncestors(filename, path, pathLen - 1, leafIndex,
                                    targetMaxKey) != 1) {
                    return false;
                }
                if (updateAncestors(filename, path, pathLen - 1, rightIndex,
                                    rightMaxKey) != 1) {
                    return false;
                }
                return true;
            }
        }
    }

    return false;
}
