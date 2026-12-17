#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include "Trie.h"
#include "History.h"
using namespace std;

const int    K         = 5;                  // suggestions shown per search
const string DICT_FILE = "dictionary.txt";
const string SAVE_FILE = "saved.txt";

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return trim(s);
}

void printSuggestions(const vector<pair<string, int>>& res) {
    for (size_t i = 0; i < res.size(); i++)
        cout << "  " << i + 1 << ". " << res[i].first
             << " (" << res[i].second << ")\n";
}

void showMenu() {
    cout << "\n===== AUTOCOMPLETE SEARCH =====\n"
         << "1. Search suggestions by prefix\n"
         << "2. Insert a new word\n"
         << "3. Search for a word\n"
         << "4. Delete a word\n"
         << "5. Select a suggestion (increase frequency)\n"
         << "6. Recent searches\n"
         << "7. Save and exit\n";
}

int main() {
    AutocompleteTrie trie;
    SearchHistory history;

    int loaded = trie.loadFromFile(SAVE_FILE);
    if (loaded >= 0) {
        cout << "Loaded " << loaded << " words from " << SAVE_FILE << "\n";
    } else {
        loaded = trie.loadFromFile(DICT_FILE);
        if (loaded < 0) {
            cout << "Could not open " << DICT_FILE << "\n";
            return 1;
        }
        cout << "Loaded " << loaded << " words from " << DICT_FILE << "\n";
    }

    bool running = true;
    while (running) {
        showMenu();
        string line = readLine("Enter your choice: ");
        if (!cin) break;                       // input closed
        int choice = atoi(line.c_str());

        switch (choice) {
        case 1: {   // search by prefix
            string prefix = readLine("Enter prefix (empty = most searched): ");
            if (!prefix.empty() && !normalize(prefix)) {
                cout << "Invalid prefix. Use letters a-z only.\n";
                break;
            }
            vector<pair<string, int>> res = trie.suggest(prefix, K);
           if (res.empty()) {
                if (prefix.empty()) cout << "No words searched yet.\n";
                else cout << "No suggestions found for \"" << prefix << "\".\n";
            }
             else {
                if (prefix.empty()) cout << "Most searched words:\n";
                else cout << "Top " << res.size() << " suggestions:\n";
                printSuggestions(res);
            }
            history.push(prefix);
            break;
        }
        case 2: {   // insert
            string word = readLine("Enter word: ");
            string f = readLine("Enter frequency (empty = 1): ");
            int freq = f.empty() ? 1 : atoi(f.c_str());
            if (freq <= 0) freq = 1;
            if (trie.insert(word, freq)) cout << "Word inserted.\n";
            else cout << "Invalid word. Use letters a-z only.\n";
            break;
        }
        case 3: {   // exact search
            string word = readLine("Enter word: ");
            if (!normalize(word)) {
                cout << "Invalid word. Use letters a-z only.\n";
                break;
            }
            if (trie.recordSearch(word)) cout << "\"" << word << "\" exists in the dictionary.\n";
            else cout << "\"" << word << "\" not found.\n";
            break;
        }
        case 4: {   // delete
            string word = readLine("Enter word to delete: ");
            if (trie.remove(word)) cout << "Word deleted.\n";
            else cout << "Word not found.\n";
            break;
        }
        case 5: {   // select a suggestion
            string prefix = readLine("Enter prefix: ");
            if (!prefix.empty() && !normalize(prefix)) {
                cout << "Invalid prefix. Use letters a-z only.\n";
                break;
            }
            vector<pair<string, int>> res = trie.suggest(prefix, K);
           if (res.empty()) {
                if (prefix.empty()) cout << "No words searched yet.\n";
                else cout << "No suggestions found for \"" << prefix << "\".\n";
                break;
            }
            printSuggestions(res);
            int pick = atoi(readLine("Select a number: ").c_str());
            if (pick < 1 || pick > (int)res.size()) {
                cout << "Invalid selection.\n";
                break;
            }
            trie.incrementFrequency(res[pick - 1].first);
            cout << "Frequency of \"" << res[pick - 1].first << "\" increased.\n";
            break;
        }
        case 6:     // history
            cout << "Recent searches:\n";
            history.show();
            break;
        case 7:     // save and exit
            if (trie.saveToFile(SAVE_FILE)) cout << "Saved to " << SAVE_FILE << ". Goodbye!\n";
            else cout << "Could not save to " << SAVE_FILE << ".\n";
            running = false;
            break;
        default:
            cout << "Invalid choice. Enter a number from 1 to 7.\n";
        }
    }
    return 0;
}