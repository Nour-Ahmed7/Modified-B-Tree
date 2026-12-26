#ifndef REDISTRIBUTION_H
#define REDISTRIBUTION_H

#include <string>
using namespace std;

// Inserts a key into a leaf that has an empty slot.
bool insert_into_nonFull_Leaf(string filename, int leafIndex, int Key, int ByteOffset);

// Redistributes one key from a full leaf to an adjacent sibling with space
// instead of splitting the leaf. Updates the separator keys in the parent
// and ancestors. Returns true if the insertion was completed by redistribution.
bool TryRedistributeLeaf(string filename, int leafIndex, int Key, int ByteOffset,
                         int path[], int pathLen);

#endif
