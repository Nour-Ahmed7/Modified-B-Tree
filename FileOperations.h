#ifndef FILEOPERATIONS_H
#define FILEOPERATIONS_H

#include <string>
#include "Node.h"

using namespace std;

// Creates the index file
void CreateIndexFileFile(string filename, int numberOfRecords);

// Displays all nodes in the file
void DisplayIndexFileContent(string filename);

// Reads a specific node
Node ReadNode(string filename, int nodeIndex);

// Writes a node at a specific position
void WriteNode(string filename, int nodeIndex, Node node);

// Allocates a free node
int AllocateNode(string filename);

#endif