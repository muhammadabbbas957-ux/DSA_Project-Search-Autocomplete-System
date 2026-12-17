#ifndef TRIE_H
#define TRIE_H

#include <string>
#include <vector>
#include <queue>
#include <fstream>

using namespace std;

struct TrieNode {
    TrieNode* children[26];
    bool isEndOfWord;
    int frequency;
    int searchCount;

    TrieNode();
};

class AutocompleteTrie {
    TrieNode* root;

    TrieNode* findNode(const string& s) const;   // node reached by s, or nullptr
    void destroy(TrieNode* node);
    bool removeHelper(TrieNode* node, const string& word, size_t depth);
    void saveHelper(TrieNode* node, string& cur, ofstream& out) const;
     struct Cmp {
        bool operator()(const pair<int, string>& a,
                        const pair<int, string>& b) const {
            if (a.first != b.first) return a.first > b.first;
            return a.second < b.second;
        }
    };
    typedef priority_queue<pair<int, string>,
                           vector<pair<int, string>>, Cmp> MinHeap;

   void dfs(TrieNode* node, string& cur, MinHeap& heap, int k, bool bySearches) const;

public:
    AutocompleteTrie();
    ~AutocompleteTrie();
    vector<pair<string, int>> suggest(const string& prefix, int k) const;
    vector<pair<string, int>> suggestByFrequency(int k) const;

    AutocompleteTrie(const AutocompleteTrie&) = delete;
    AutocompleteTrie& operator=(const AutocompleteTrie&) = delete;

    bool insert(const string& word, int freq = 1);   // false if word is invalid
    bool search(const string& word) const;
    bool startsWith(const string& prefix) const;
    int  loadFromFile(const string& filename);       // words loaded, -1 if file missing
    bool incrementFrequency(const string& word);     // false if word not found
    bool remove(const string& word);                 // false if word not found
    bool saveToFile(const string& filename) const;   // false if file can't be written
    bool recordSearch(const string& word);
};

// Lowercases s; returns false if s is empty or has characters outside a-z.
bool normalize(string& s);

#endif
