#include "Trie.h"
#include <fstream>
#include <cctype>
#include<algorithm>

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

void AutocompleteTrie::dfs(TrieNode* node, string& cur, MinHeap& heap, int k) const {
    if (node->isEndOfWord) {
        heap.push({node->frequency, cur});
        if ((int)heap.size() > k) heap.pop();
    }
    for (int i = 0; i < 26; i++) {
        if (node->children[i]) {
            cur.push_back('a' + i);
            dfs(node->children[i], cur, heap, k);
            cur.pop_back();
        }
    }
}

vector<pair<string, int>> AutocompleteTrie::suggest(const string& prefix, int k) const {
    vector<pair<string, int>> result;
    if (k <= 0) return result;

    string p = prefix;
    TrieNode* node = root;
    if (!p.empty()) {
        if (!normalize(p)) return result;   // invalid characters
        node = findNode(p);
        if (!node) return result;           // prefix not in trie
    }

    MinHeap heap;
    dfs(node, p, heap, k);

    // The heap pops worst-first, so reversing gives best-first:
    // highest frequency first, ties in alphabetical order.
    while (!heap.empty()) {
        result.push_back({heap.top().second, heap.top().first});
        heap.pop();
    }
    reverse(result.begin(), result.end());
    return result;
}
bool AutocompleteTrie::incrementFrequency(const string& word) {
    string w = word;
    if (!normalize(w)) return false;
    TrieNode* node = findNode(w);
    if (!node || !node->isEndOfWord) return false;
    node->frequency++;
    return true;
}
static bool hasChildren(const TrieNode* node) {
    for (int i = 0; i < 26; i++)
        if (node->children[i]) return true;
    return false;
}

// Returns true if 'node' can be freed by its parent.
bool AutocompleteTrie::removeHelper(TrieNode* node, const string& word, size_t depth) {
    if (!node) return false;

    if (depth == word.size()) {
        if (!node->isEndOfWord) return false;
        node->isEndOfWord = false;
        node->frequency = 0;
        return !hasChildren(node);
    }

    int idx = word[depth] - 'a';
    bool shouldDelete = removeHelper(node->children[idx], word, depth + 1);

    if (shouldDelete) {
        delete node->children[idx];
        node->children[idx] = nullptr;
        return !node->isEndOfWord && !hasChildren(node);
    }
    return false;
}

bool AutocompleteTrie::remove(const string& word) {
    string w = word;
    if (!normalize(w)) return false;
    if (!search(w)) return false;
    removeHelper(root, w, 0);
    return true;
}
void AutocompleteTrie::saveHelper(TrieNode* node, string& cur, ofstream& out) const {
    if (node->isEndOfWord)
        out << cur << " " << node->frequency << "\n";
    for (int i = 0; i < 26; i++) {
        if (node->children[i]) {
            cur.push_back('a' + i);
            saveHelper(node->children[i], cur, out);
            cur.pop_back();
        }
    }
}

bool AutocompleteTrie::saveToFile(const string& filename) const {
    ofstream out(filename);
    if (!out) return false;
    string cur;
    saveHelper(root, cur, out);
    return true;
}