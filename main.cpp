#include <iostream>
#include "Trie.h"
using namespace std;

int main() {
    AutocompleteTrie trie;

    int loaded = trie.loadFromFile("dictionary.txt");
    if (loaded < 0) { cout << "Could not open dictionary.txt\n"; return 1; }
    cout << "Loaded " << loaded << " words\n\n";

    cout << boolalpha;
    cout << "search(apple)       : " << trie.search("apple") << "\n";        // true
    cout << "search(app)         : " << trie.search("app") << "\n";          // false
    cout << "startsWith(app)     : " << trie.startsWith("app") << "\n";      // true
    cout << "startsWith(xyz)     : " << trie.startsWith("xyz") << "\n";      // false
    cout << "search(APPLE)       : " << trie.search("APPLE") << "\n";        // true
    cout << "insert(ap1e)        : " << trie.insert("ap1e") << "\n";         // false
    cout << "insert(apricot, 30) : " << trie.insert("apricot", 30) << "\n";  // true
    cout << "search(apricot)     : " << trie.search("apricot") << "\n";      // true

    return 0;
}