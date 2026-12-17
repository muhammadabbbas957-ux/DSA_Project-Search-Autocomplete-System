#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <string>
#include "Trie.h"
#include "Naive.h"
using namespace std;
using namespace std::chrono;

const int K = 5;
const int NUM_QUERIES = 1000;

// Unique 6-letter word for index i (the multiplier is coprime with 26^6).
string makeWord(long long i) {
    long long n = (i * 48271LL) % 308915776LL;   // 26^6
    string w(6, 'a');
    for (int p = 5; p >= 0; p--) { w[p] = 'a' + n % 26; n /= 26; }
    return w;
}

template <class T>
double avgMicros(T& obj, const vector<string>& queries) {
    size_t sink = 0;
    high_resolution_clock::time_point start = high_resolution_clock::now();
    for (size_t i = 0; i < queries.size(); i++)
        sink += obj.suggest(queries[i], K).size();
    high_resolution_clock::time_point end = high_resolution_clock::now();
    if (sink == (size_t)-1) cout << "";   // keeps the loop from being optimised away
    return duration<double, micro>(end - start).count() / queries.size();
}

int main() {
    int sizes[] = {1000, 10000, 100000};

    cout << "Words    Trie build(ms)  Trie(us/query)  Naive(us/query)  Speedup  Match\n";
    cout << "-----------------------------------------------------------------------\n";

    for (int s = 0; s < 3; s++) {
        int N = sizes[s];

        vector<string> words(N);
        vector<int> freqs(N);
        for (int i = 0; i < N; i++) {
            words[i] = makeWord(i);
            freqs[i] = 1 + (int)((i * 7919LL) % 1000);
        }

        // Build the trie (timed)
        AutocompleteTrie* trie = new AutocompleteTrie();
        high_resolution_clock::time_point b0 = high_resolution_clock::now();
        for (int i = 0; i < N; i++) trie->insert(words[i], freqs[i]);
        high_resolution_clock::time_point b1 = high_resolution_clock::now();
        double buildMs = duration<double, milli>(b1 - b0).count();

        // Build the naive list
        NaiveAutocomplete naive;
        for (int i = 0; i < N; i++) naive.addUnchecked(words[i], freqs[i]);

        // 3-letter prefixes taken from real words, so every query has a match
        vector<string> queries;
        for (int q = 0; q < NUM_QUERIES; q++)
            queries.push_back(words[(q * 997) % N].substr(0, 3));

        // Correctness: both must return the same words in the same order
        bool match = true;
        for (size_t q = 0; q < queries.size() && match; q++) {
            vector<pair<string, int>> a = trie->suggest(queries[q], K);
            vector<string> b = naive.suggest(queries[q], K);
            if (a.size() != b.size()) { match = false; break; }
            for (size_t i = 0; i < a.size(); i++)
                if (a[i].first != b[i]) { match = false; break; }
        }

        double tTrie  = avgMicros(*trie, queries);
        double tNaive = avgMicros(naive, queries);

        cout << left  << setw(9) << N
             << right << fixed << setprecision(2)
             << setw(12) << buildMs
             << setw(16) << tTrie
             << setw(17) << tNaive
             << setw(8)  << tNaive / tTrie << "x"
             << "  " << (match ? "yes" : "NO") << "\n";

        delete trie;
    }
    return 0;
}