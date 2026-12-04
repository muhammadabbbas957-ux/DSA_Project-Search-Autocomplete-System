#include "Trie.h"
#include <fstream>
#include <cctype>

TrieNode::TrieNode() : isEndOfWord(false), frequency(0) {
    for (int i = 0; i < 26; i++) children[i] = nullptr;
}

bool normalize(string& s) {
    if (s.empty()) return false;
    for (char& c : s) {
        c = tolower((unsigned char)c);
        if (c < 'a' || c > 'z') return false;
    }
    return true;
}

AutocompleteTrie::AutocompleteTrie() { root = new TrieNode(); }

AutocompleteTrie::~AutocompleteTrie() { destroy(root); }

void AutocompleteTrie::destroy(TrieNode* node) {
    if (!node) return;
    for (int i = 0; i < 26; i++) destroy(node->children[i]);
    delete node;
}

TrieNode* AutocompleteTrie::findNode(const string& s) const {
    TrieNode* node = root;
    for (char c : s) {
        if (c < 'a' || c > 'z') return nullptr;
        node = node->children[c - 'a'];
        if (!node) return nullptr;
    }
    return node;
}

bool AutocompleteTrie::insert(const string& word, int freq) {
    string w = word;
    if (!normalize(w)) return false;

    TrieNode* node = root;
    for (char c : w) {
        int idx = c - 'a';
        if (!node->children[idx]) node->children[idx] = new TrieNode();
        node = node->children[idx];
    }
    node->isEndOfWord = true;
    node->frequency += freq;
    return true;
}

bool AutocompleteTrie::search(const string& word) const {
    string w = word;
    if (!normalize(w)) return false;
    TrieNode* node = findNode(w);
    return node && node->isEndOfWord;
}

bool AutocompleteTrie::startsWith(const string& prefix) const {
    string p = prefix;
    if (!normalize(p)) return false;
    return findNode(p) != nullptr;
}

int AutocompleteTrie::loadFromFile(const string& filename) {
    ifstream file(filename);
    if (!file) return -1;

    string word;
    int freq, count = 0;
    while (file >> word >> freq)
        if (insert(word, freq)) count++;
    return count;
}