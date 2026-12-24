#include <iostream>
#include "FileOperations.h"
#include "Insert.h"
#include "Search.h"
#include "SplitInfo.h"

using namespace std;

int main()
{
    CreateIndexFileFile("index.dat", 10);

    cout << "Insert 10: "
         << InsertNewRecordAtIndex("index.dat", 10, 100) << endl;

    cout << "Insert 24: "
         << InsertNewRecordAtIndex("index.dat", 24, 240) << endl;

    cout << "Insert 14: "
         << InsertNewRecordAtIndex("index.dat", 14, 140) << endl;

    cout << "Insert 7: "
         << InsertNewRecordAtIndex("index.dat", 7, 70) << endl;

    cout << "Insert 3: "
         << InsertNewRecordAtIndex("index.dat", 3, 30) << endl;
    cout << "Insert 19: "
         << InsertNewRecordAtIndex("index.dat", 19, 190) << endl;

    InsertNewRecordAtIndex("index.dat", 5, 50);
    InsertNewRecordAtIndex("index.dat", 1, 10);
    InsertNewRecordAtIndex("index.dat", 15, 150);
    InsertNewRecordAtIndex("index.dat", 30, 300);

    SplitInfo info;

    int result = InsertNewRecordAtIndex(
        "index.dat",
        2,
        20,
        &info);

    cout << "Insert 2 result: " << result << endl;

    cout << "Old Node: " << info.oldNodeIndex << endl;
    cout << "New Node: " << info.newNodeIndex << endl;
    cout << "Left Max Key: " << info.leftMaxKey << endl;
    cout << "Right Max Key: " << info.rightMaxKey << endl;

    DisplayIndexFileContent("index.dat");
    DisplayIndexFileContent("index.dat");

    cout << "\nSearch Tests:\n";

    cout << "Search 3: "
         << SearchARecord("index.dat", 3) << endl;

    cout << "Search 19: "
         << SearchARecord("index.dat", 19) << endl;

    cout << "Search 24: "
         << SearchARecord("index.dat", 24) << endl;

    cout << "Search 100: "
         << SearchARecord("index.dat", 100) << endl;

    return 0;
}