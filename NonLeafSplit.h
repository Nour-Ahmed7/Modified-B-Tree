#ifndef NON_LEAF_SPLIT_H
#define NON_LEAF_SPLIT_H

#include <string>

using namespace std;

// Updates the maximum key for childNodeIndex through path, ordered root to parent.
// pathLen must include the root and end at the parent of childNodeIndex.
int updateAncestors(string filename, const int path[], int pathLen,
                    int childNodeIndex, int newMaxKey);

// Replaces nodeIndex with the first three entries and writes the last three
// entries to an allocated node. entries contains six (Key, childIndex) pairs.
// Returns the allocated right-node index, or -1 if allocation fails.
int splitNonLeafNode(string filename, int nodeIndex, const int entries[6][2],
                     int& leftMaxKey, int& rightMaxKey);

// Splits the six entries into two allocated children while keeping the root at 1.
// Returns 1 on success, or -1 if two free nodes are not available.
int splitRootNode(string filename, const int entries[6][2]);

// Updates childNodeIndex in the last path node and optionally inserts a split
// child (newMaxKey, newChildIndex). A negative newChildIndex means no split.
// Returns 1 on success, or -1 for an invalid path, node, or failed allocation.
int insertIntoParent(string filename, const int path[], int pathLen,
                     int childNodeIndex, int childMaxKey,
                     int newMaxKey = -1, int newChildIndex = -1);

#endif
