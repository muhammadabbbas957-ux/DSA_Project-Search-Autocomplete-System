#ifndef TRIE_H
#define TRIE_H

#include <string>
using namespace std;

struct TrieNode {
    TrieNode* children[26];
    bool isEndOfWord;
    int frequency;

    TrieNode();
};

class AutocompleteTrie {
    TrieNode* root;

    TrieNode* findNode(const string& s) const;   // node reached by s, or nullptr
    void destroy(TrieNode* node);

public:
    AutocompleteTrie();
    ~AutocompleteTrie();

    AutocompleteTrie(const AutocompleteTrie&) = delete;
    AutocompleteTrie& operator=(const AutocompleteTrie&) = delete;

    bool insert(const string& word, int freq = 1);   // false if word is invalid
    bool search(const string& word) const;
    bool startsWith(const string& prefix) const;
    int  loadFromFile(const string& filename);       // words loaded, -1 if file missing
};

// Lowercases s; returns false if s is empty or has characters outside a-z.
bool normalize(string& s);

#endif