#ifndef HISTORY_H
#define HISTORY_H

#include <string>
#include <iostream>
using namespace std;

// Stack of recent searches, stored in a fixed-size array.
// Top of the stack = most recent search. When full, the oldest is dropped.
class SearchHistory {
    static const int CAPACITY = 5;
    string items[CAPACITY];
    int count;

public:
    SearchHistory() : count(0) {}

    bool isEmpty() const { return count == 0; }
    int  size() const    { return count; }

    void push(const string& s) {
        if (s.empty()) return;                          // ignore empty searches
        if (count > 0 && items[count - 1] == s) return; // ignore immediate repeat
        if (count == CAPACITY) {                        // full: drop the oldest
            for (int i = 1; i < CAPACITY; i++) items[i - 1] = items[i];
            count--;
        }
        items[count++] = s;
    }

    bool pop(string& out) {
        if (count == 0) return false;
        out = items[--count];
        return true;
    }

    // Prints from the top of the stack down (most recent first).
    void show() const {
        if (count == 0) { cout << "  No recent searches\n"; return; }
        for (int i = count - 1, n = 1; i >= 0; i--, n++)
            cout << "  " << n << ". " << items[i] << "\n";
    }
};

#endif