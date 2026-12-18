#ifndef NAIVE_H
#define NAIVE_H

#include <vector>
#include <string>
using namespace std;

class NaiveAutocomplete {
    vector<pair<string, int>> words;   // (word, frequency)

    typedef pair<int, string> Match;
    typedef vector<Match> MatchList;

    static bool comesBefore(const Match& a, const Match& b) {
        if (a.first != b.first) return a.first > b.first;
        return a.second < b.second;
    }

    // Merge the already sorted ranges [first, middle) and [middle, last).
    static void mergeRanges(MatchList& items, MatchList& buffer,
                            size_t first, size_t middle, size_t last) {
        size_t left = first;
        size_t right = middle;
        size_t output = first;

        while (left < middle && right < last) {
            // Taking the left item on equality keeps the merge stable.
            if (comesBefore(items[right], items[left]))
                buffer[output++] = items[right++];
            else
                buffer[output++] = items[left++];
        }

        while (left < middle) buffer[output++] = items[left++];
        while (right < last) buffer[output++] = items[right++];

        for (size_t i = first; i < last; i++)
            items[i] = buffer[i];
    }

    static void mergeSortRange(MatchList& items, MatchList& buffer,
                               size_t first, size_t last) {
        if (last - first <= 1) return;

        size_t middle = first + (last - first) / 2;
        mergeSortRange(items, buffer, first, middle);
        mergeSortRange(items, buffer, middle, last);
        mergeRanges(items, buffer, first, middle, last);
    }

    static void mergeSortMatches(MatchList& items) {
        if (items.size() < 2) return;
        MatchList buffer(items.size());
        mergeSortRange(items, buffer, 0, items.size());
    }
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

        mergeSortMatches(matches);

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