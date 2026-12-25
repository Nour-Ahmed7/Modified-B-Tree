#include "NonLeafSplit.h"

#include <algorithm>
#include <fstream>
#include <vector>

#include "FileOperations.h"

namespace {

struct Entry {
    int key;
    int childIndex;
};

bool entryLess(const Entry& left, const Entry& right) {
    if (left.key != right.key) {
        return left.key < right.key;
    }
    return left.childIndex < right.childIndex;
}

bool readEntries(const Node& node, vector<Entry>& entries) {
    if (node.values[0] != 1) {
        return false;
    }

    entries.clear();
    for (int slot = 1; slot < 11; slot += 2) {
        int key = node.values[slot];
        int childIndex = node.values[slot + 1];
        if (key == -1 && childIndex == -1) {
            break;
        }
        if (key == -1 || childIndex < 0 || entries.size() >= 5) {
            return false;
        }
        entries.push_back(Entry{key, childIndex});
    }
    return true;
}

void writeInternalNode(string filename, int nodeIndex,
                       const vector<Entry>& entries, size_t first,
                       size_t count) {
    Node node;
    for (int i = 0; i < 11; ++i) {
        node.values[i] = -1;
    }
    node.values[0] = 1;
    for (size_t i = 0; i < count; ++i) {
        node.values[1 + static_cast<int>(i) * 2] = entries[first + i].key;
        node.values[2 + static_cast<int>(i) * 2] = entries[first + i].childIndex;
    }
    WriteNode(filename, nodeIndex, node);
}

bool hasFreeNodes(string filename, int required) {
    ifstream file(filename.c_str(), ios::binary);
    if (!file) {
        return false;
    }
    file.seekg(0, ios::end);
    streamoff fileSize = file.tellg();
    if (fileSize < static_cast<streamoff>(sizeof(Node)) ||
        fileSize % static_cast<streamoff>(sizeof(Node)) != 0) {
        return false;
    }
    int nodeCount = static_cast<int>(fileSize / sizeof(Node));
    file.close();

    Node header = ReadNode(filename, 0);
    int current = header.values[1];
    vector<int> visited;
    while (current != -1) {
        if (current <= 0 || current >= nodeCount ||
            find(visited.begin(), visited.end(), current) != visited.end()) {
            return false;
        }
        Node freeNode = ReadNode(filename, current);
        if (freeNode.values[0] != -1) {
            return false;
        }
        visited.push_back(current);
        if (static_cast<int>(visited.size()) >= required) {
            return true;
        }
        current = freeNode.values[1];
    }
    return false;
}

bool makeSortedEntries(const int source[6][2], vector<Entry>& entries) {
    entries.clear();
    for (int i = 0; i < 6; ++i) {
        if (source[i][0] == -1 || source[i][1] < 0) {
            return false;
        }
        entries.push_back(Entry{source[i][0], source[i][1]});
    }
    sort(entries.begin(), entries.end(), entryLess);
    for (size_t i = 1; i < entries.size(); ++i) {
        if (entries[i - 1].childIndex == entries[i].childIndex) {
            return false;
        }
    }
    return true;
}

bool updateParentEntry(string filename, int parentIndex, int childIndex,
                       int maxKey, vector<Entry>& entries) {
    Node parent = ReadNode(filename, parentIndex);
    if (!readEntries(parent, entries)) {
        return false;
    }

    bool found = false;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].childIndex == childIndex) {
            entries[i].key = maxKey;
            found = true;
            break;
        }
    }
    if (!found) {
        return false;
    }
    sort(entries.begin(), entries.end(), entryLess);
    return true;
}

} // namespace

int updateAncestors(string filename, const int path[], int pathLen,
                    int childNodeIndex, int newMaxKey) {
    if (path == NULL || pathLen <= 0 || path[0] != 1 ||
        childNodeIndex < 0 || newMaxKey < 0) {
        return -1;
    }

    int childIndex = childNodeIndex;
    int childMaxKey = newMaxKey;
    for (int i = pathLen - 1; i >= 0; --i) {
        vector<Entry> entries;
        if (!updateParentEntry(filename, path[i], childIndex, childMaxKey,
                               entries)) {
            return -1;
        }
        writeInternalNode(filename, path[i], entries, 0, entries.size());
        if (i > 0) {
            childIndex = path[i];
            childMaxKey = entries.back().key;
        }
    }
    return 1;
}

int splitNonLeafNode(string filename, int nodeIndex, const int entries[6][2],
                     int& leftMaxKey, int& rightMaxKey) {
    if (nodeIndex < 0 || entries == NULL) {
        return -1;
    }

    vector<Entry> sortedEntries;
    if (!makeSortedEntries(entries, sortedEntries)) {
        return -1;
    }

    int rightNodeIndex = AllocateNode(filename);
    if (rightNodeIndex < 0) {
        return -1;
    }
    writeInternalNode(filename, nodeIndex, sortedEntries, 0, 3);
    writeInternalNode(filename, rightNodeIndex, sortedEntries, 3, 3);

    leftMaxKey = sortedEntries[2].key;
    rightMaxKey = sortedEntries[5].key;
    return rightNodeIndex;
}

int splitRootNode(string filename, const int entries[6][2]) {
    if (entries == NULL || !hasFreeNodes(filename, 2)) {
        return -1;
    }

    vector<Entry> sortedEntries;
    if (!makeSortedEntries(entries, sortedEntries)) {
        return -1;
    }

    int leftChildIndex = AllocateNode(filename);
    if (leftChildIndex < 0) {
        return -1;
    }
    int rightChildIndex = AllocateNode(filename);
    if (rightChildIndex < 0) {
        return -1;
    }

    writeInternalNode(filename, leftChildIndex, sortedEntries, 0, 3);
    writeInternalNode(filename, rightChildIndex, sortedEntries, 3, 3);

    Node root;
    for (int i = 0; i < 11; ++i) {
        root.values[i] = -1;
    }
    root.values[0] = 1;
    root.values[1] = sortedEntries[2].key;
    root.values[2] = leftChildIndex;
    root.values[3] = sortedEntries[5].key;
    root.values[4] = rightChildIndex;
    WriteNode(filename, 1, root);
    return 1;
}

int insertIntoParent(string filename, const int path[], int pathLen,
                     int childNodeIndex, int childMaxKey, int newMaxKey,
                     int newChildIndex) {
    if (path == NULL || pathLen <= 0 || path[0] != 1 ||
        childNodeIndex < 0 || childMaxKey < 0 || newChildIndex < -1 ||
        (newChildIndex == -1 && newMaxKey != -1) ||
        (newChildIndex >= 0 && newMaxKey < 0)) {
        return -1;
    }
    if (newChildIndex == -1) {
        return updateAncestors(filename, path, pathLen, childNodeIndex,
                               childMaxKey);
    }

    int currentChildIndex = childNodeIndex;
    int currentMaxKey = childMaxKey;
    int pendingChildIndex = newChildIndex;
    int pendingMaxKey = newMaxKey;

    for (int i = pathLen - 1; i >= 0; --i) {
        int parentIndex = path[i];
        vector<Entry> entries;
        if (!updateParentEntry(filename, parentIndex, currentChildIndex,
                               currentMaxKey, entries)) {
            return -1;
        }
        for (size_t j = 0; j < entries.size(); ++j) {
            if (entries[j].childIndex == pendingChildIndex) {
                return -1;
            }
        }
        entries.push_back(Entry{pendingMaxKey, pendingChildIndex});
        sort(entries.begin(), entries.end(), entryLess);

        if (entries.size() <= 5) {
            writeInternalNode(filename, parentIndex, entries, 0, entries.size());
            if (i == 0) {
                return 1;
            }
            currentChildIndex = parentIndex;
            currentMaxKey = entries.back().key;
            pendingChildIndex = -1;
            return updateAncestors(filename, path, i, currentChildIndex,
                                   currentMaxKey);
        }

        if (entries.size() != 6) {
            return -1;
        }

        int sixEntries[6][2];
        for (int j = 0; j < 6; ++j) {
            sixEntries[j][0] = entries[j].key;
            sixEntries[j][1] = entries[j].childIndex;
        }

        if (parentIndex == 1) {
            return splitRootNode(filename, sixEntries);
        }

        int leftMaxKey = -1;
        int rightMaxKey = -1;
        int rightNodeIndex = splitNonLeafNode(filename, parentIndex,
                                               sixEntries, leftMaxKey,
                                               rightMaxKey);
        if (rightNodeIndex < 0) {
            return -1;
        }
        if (i == 0) {
            return -1;
        }

        currentChildIndex = parentIndex;
        currentMaxKey = leftMaxKey;
        pendingChildIndex = rightNodeIndex;
        pendingMaxKey = rightMaxKey;
    }
    return -1;
}
