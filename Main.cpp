#include <iostream>
#include "FileOperations.h"

using namespace std;

int main() {

    CreateIndexFileFile("index.dat", 10);

    DisplayIndexFileContent("index.dat");

    return 0;
}