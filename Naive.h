#ifndef NAIVE_H
#define NAIVE_H

#include <vector>
#include <string>
#include <algorithm>
using namespace std;

class NaiveAutocomplete {
    vector<pair<string, int>> words;   // (word, frequency)

    static bool startsWith(const string& w, const string& prefix) {
        if (prefix.size() > w.size()) return false;
        for (size_t i = 0; i < prefix.size(); i++)
            if (w[i] != prefix[i]) return false;
        return true;
    }

public:
    void insert(const string& word, int freq = 1) {
        for (auto& p : words) {
            if (p.first == word) { p.second += freq; return; }
        }
        words.push_back({word, freq});
    }

    vector<string> suggest(const string& prefix, int k) {
        vector<pair<int, string>> matches;
        for (const auto& p : words)
            if (startsWith(p.first, prefix))
                matches.push_back({p.second, p.first});

        sort(matches.begin(), matches.end(),
             [](const pair<int, string>& a, const pair<int, string>& b) {
                 if (a.first != b.first) return a.first > b.first;
                 return a.second < b.second;
             });

        vector<string> result;
        for (int i = 0; i < (int)matches.size() && i < k; i++)
            result.push_back(matches[i].second);
        return result;
    }

    void incrementFrequency(const string& word) {
        for (auto& p : words)
            if (p.first == word) { p.second++; return; }
    }
    void addUnchecked(const string& word, int freq) {
        words.push_back({word, freq});
    }
};

#endif