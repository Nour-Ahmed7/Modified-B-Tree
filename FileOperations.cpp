#include <iostream>
#include <fstream>
#include "FileOperations.h"

using namespace std;

// Reads a specific node from the binary file
// ==========================================
Node ReadNode(string filename, int nodeIndex) {

    Node node;

    // Initialize node with -1
    for (int i = 0; i < 11; i++) {
        node.values[i] = -1;
    }

    // Open the file in binary read mode
    ifstream file(filename, ios::binary);

    if (!file) {
        return node;
    }

    // Calculate the node position
    int position = nodeIndex * sizeof(Node);

    // Move to the required node
    file.seekg(position, ios::beg);

    // Read the node
    file.read((char*)&node, sizeof(Node));

    file.close();

    return node;
}

// Writes a node at a specific position
// ====================================
void WriteNode(string filename, int nodeIndex, Node node) {

    // Open the file for reading and writing
    fstream file(filename, ios::binary | ios::in | ios::out);

    if (!file) {
        return;
    }

    // Calculate the node position
    int position = nodeIndex * sizeof(Node);

    // Move the writing pointer
    file.seekp(position, ios::beg);

    // Write the node
    file.write((char*)&node, sizeof(Node));

    file.close();
}


// Creates and initializes the index file
// ======================================
void CreateIndexFileFile(string filename, int numberOfRecords) {

    // Open the file in binary write mode
    ofstream file(filename, ios::binary);

    if (!file) {
        return;
    }

    Node node;

    // Initialize all nodes
    for (int i = 0; i < numberOfRecords; i++) {

        // Initialize all values with -1
        for (int j = 0; j < 11; j++) {
            node.values[j] = -1;
        }

        // Link to the next free node
        if (i < numberOfRecords - 1) {
            node.values[1] = i + 1;
        }

        // Write the node to the file
        file.write((char*)&node, sizeof(Node));
    }

    file.close();
}

// Displays all nodes in the index file
// ====================================
void DisplayIndexFileContent(string filename) {

    // Open the file in binary read mode
    ifstream file(filename, ios::binary);

    if (!file) {
        cout << "Cannot open the file." << endl;
        return;
    }

    Node node;
    int nodeIndex = 0;

    // Read nodes until the end of the file
    while (file.read((char*)&node, sizeof(Node))) {

        cout << "Node " << nodeIndex << ": ";

        // Display all node values
        for (int i = 0; i < 11; i++) {
            cout << node.values[i] << " ";
        }

        cout << endl;
        nodeIndex++;
    }

    file.close();
}

// Allocates a free node from the free list
int AllocateNode(string filename) {

    // Read the free list header
    Node header = ReadNode(filename, 0);

    // Get the first free node index
    int freeNodeIndex = header.values[1];

    // Check if no free nodes are available
    if (freeNodeIndex == -1) {
        return -1;
    }

    // Read the first free node
    Node freeNode = ReadNode(filename, freeNodeIndex);

    // Update the free list header
    header.values[1] = freeNode.values[1];

    // Save the updated header
    WriteNode(filename, 0, header);

    // Return the allocated node index
    return freeNodeIndex;
}

