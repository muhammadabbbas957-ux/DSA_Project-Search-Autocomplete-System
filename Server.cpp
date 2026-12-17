// server.cpp - Thin HTTP bridge for AutocompleteTrie & SearchHistory
// Keeps Trie.h, Trie.cpp, history.h, Naive.h, and main.cpp 100% unchanged.
//
// Compile on Windows (MinGW / g++):
//   g++ -std=c++17 -O2 Trie.cpp server.cpp -o server.exe -lws2_32
//
// Run (default port 8080, or pass a custom port like: server.exe 8085):
//   ./server.exe

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <chrono>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET SocketType;
    #define CLOSE_SOCKET closesocket
    #define INVALID_SOCK INVALID_SOCKET
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    typedef int SocketType;
    #define CLOSE_SOCKET close
    #define INVALID_SOCK (-1)
#endif

#include "Trie.h"
#include "history.h"

using namespace std;
using namespace std::chrono;

const int    DEFAULT_PORT = 8080;
const int    DEFAULT_K    = 5;
const string DICT_FILE    = "dictionary.txt";
const string SAVE_FILE    = "saved.txt";
const string HTML_FILE    = "index.html";

// ---------- Small Helpers ----------

string jsonEscape(const string& s) {
    string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        if (c == '"')       out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else                out += c;
    }
    return out;
}

int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

string urlDecode(const string& s) {
    string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size()) {
            int hi = hexVal(s[i + 1]);
            int lo = hexVal(s[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out += static_cast<char>((hi << 4) | lo);
                i += 2;
            } else {
                out += s[i];
            }
        } else {
            out += s[i];
        }
    }
    return out;
}

string getQueryParam(const string& query, const string& key) {
    size_t pos = 0;
    while (pos < query.size()) {
        size_t amp = query.find('&', pos);
        string pair = (amp == string::npos) ? query.substr(pos) : query.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        string k = (eq == string::npos) ? pair : pair.substr(0, eq);
        if (k == key) {
            return (eq == string::npos) ? "" : urlDecode(pair.substr(eq + 1));
        }
        if (amp == string::npos) break;
        pos = amp + 1;
    }
    return "";
}

// Read all items from SearchHistory without modifying history.h
vector<string> readHistory(SearchHistory& history) {
    vector<string> items;
    string item;
    while (history.pop(item)) {
        items.push_back(item);
    }
    for (int i = static_cast<int>(items.size()) - 1; i >= 0; i--) {
        history.push(items[i]);
    }
    return items; // most recent first
}

string historyToJsonArray(SearchHistory& history) {
    vector<string> items = readHistory(history);
    ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < items.size(); i++) {
        if (i > 0) oss << ",";
        oss << "\"" << jsonEscape(items[i]) << "\"";
    }
    oss << "]";
    return oss.str();
}

string readFileText(const string& path) {
    ifstream in(path, ios::binary);
    if (!in) return "";
    ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void sendResponse(SocketType client, int status, const string& statusText,
                  const string& contentType, const string& body) {
    ostringstream hdr;
    hdr << "HTTP/1.1 " << status << " " << statusText << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Cache-Control: no-store\r\n"
        << "Connection: close\r\n\r\n";

    string full = hdr.str() + body;
    size_t sent = 0;
    while (sent < full.size()) {
        int n = static_cast<int>(send(client, full.data() + sent,
                                      static_cast<int>(full.size() - sent), 0));
        if (n <= 0) break;
        sent += n;
    }
}

// ---------- Request Router ----------

void handleClient(SocketType client, AutocompleteTrie& trie, SearchHistory& history,
                  int loadedWords, const string& sourceFile) {
    char buf[4096];
    int received = static_cast<int>(recv(client, buf, sizeof(buf) - 1, 0));
    if (received <= 0) return;
    buf[received] = '\0';

    istringstream req(buf);
    string method, target;
    req >> method >> target;

    string path = target;
    string query;
    size_t qpos = target.find('?');
    if (qpos != string::npos) {
        path = target.substr(0, qpos);
        query = target.substr(qpos + 1);
    }

    // 1. Serve Web UI
    if (method == "GET" && (path == "/" || path == "/index.html")) {
        string html = readFileText(HTML_FILE);
        if (html.empty()) {
            sendResponse(client, 404, "Not Found", "text/plain",
                         HTML_FILE + " not found in the server's working directory.");
        } else {
            sendResponse(client, 200, "OK", "text/html; charset=utf-8", html);
        }
        return;
    }

    // 2. Startup info
    if (method == "GET" && path == "/api/info") {
        ostringstream oss;
        oss << "{\"loaded\":" << loadedWords
            << ",\"source\":\"" << jsonEscape(sourceFile) << "\""
            << ",\"history\":" << historyToJsonArray(history) << "}";
        sendResponse(client, 200, "OK", "application/json", oss.str());
        return;
    }

    // 3. Live prefix suggestions
    if (method == "GET" && path == "/api/suggest") {
        string prefix = getQueryParam(query, "prefix");
        string kStr   = getQueryParam(query, "k");
        int k = kStr.empty() ? DEFAULT_K : atoi(kStr.c_str());
        if (k <= 0) k = DEFAULT_K;
        if (k > 25) k = 25;

        string clean = prefix;
        bool valid = prefix.empty() || normalize(clean);

        vector<pair<string, int>> res;
        double micros = 0.0;
        string mode = clean.empty() ? "most_searched" : "prefix";
        if (valid) {
            auto t0 = high_resolution_clock::now();
            res = trie.suggest(clean, k);
            if (clean.empty() && res.empty()) {
                res = trie.suggestByFrequency(k);
                mode = "popular_fallback";
            }
            auto t1 = high_resolution_clock::now();
            micros = duration<double, micro>(t1 - t0).count();
        }

        ostringstream oss;
        oss << fixed << setprecision(2);
        oss << "{\"prefix\":\"" << jsonEscape(clean) << "\""
            << ",\"valid\":" << (valid ? "true" : "false")
            << ",\"mode\":\"" << mode << "\""
            << ",\"time_us\":" << micros
            << ",\"suggestions\":[";
        for (size_t i = 0; i < res.size(); i++) {
            if (i > 0) oss << ",";
            oss << "{\"word\":\"" << jsonEscape(res[i].first)
                << "\",\"score\":" << res[i].second << "}";
        }
        oss << "]}";
        sendResponse(client, 200, "OK", "application/json", oss.str());
        return;
    }

    // 4. Select suggestion (boost frequency + push to history)
    if (method == "POST" && path == "/api/select") {
        string word = getQueryParam(query, "word");
        bool ok = trie.incrementFrequency(word);
        if (ok) {
            string clean = word;
            normalize(clean);
            history.push(clean);
        }
        ostringstream oss;
        oss << "{\"ok\":" << (ok ? "true" : "false")
            << ",\"word\":\"" << jsonEscape(word) << "\""
            << ",\"history\":" << historyToJsonArray(history) << "}";
        sendResponse(client, 200, "OK", "application/json", oss.str());
        return;
    }

    // 5. Exact word search (recordSearch + push to history)
    if (method == "POST" && path == "/api/search") {
        string word = getQueryParam(query, "word");
        string clean = word;
        bool valid = normalize(clean);
        bool found = valid && trie.recordSearch(clean);
        if (found) history.push(clean);

        ostringstream oss;
        oss << "{\"valid\":" << (valid ? "true" : "false")
            << ",\"found\":" << (found ? "true" : "false")
            << ",\"word\":\"" << jsonEscape(clean) << "\""
            << ",\"history\":" << historyToJsonArray(history) << "}";
        sendResponse(client, 200, "OK", "application/json", oss.str());
        return;
    }

    // 6. Insert new word
    if (method == "POST" && path == "/api/insert") {
        string word = getQueryParam(query, "word");
        string fStr = getQueryParam(query, "freq");
        int freq = fStr.empty() ? 1 : atoi(fStr.c_str());
        if (freq <= 0) freq = 1;

        bool ok = trie.insert(word, freq);
        ostringstream oss;
        oss << "{\"ok\":" << (ok ? "true" : "false")
            << ",\"word\":\"" << jsonEscape(word) << "\""
            << ",\"freq\":" << freq << "}";
        sendResponse(client, 200, "OK", "application/json", oss.str());
        return;
    }

    // 7. Delete word
    if (method == "POST" && path == "/api/delete") {
        string word = getQueryParam(query, "word");
        bool ok = trie.remove(word);
        ostringstream oss;
        oss << "{\"ok\":" << (ok ? "true" : "false")
            << ",\"word\":\"" << jsonEscape(word) << "\"}";
        sendResponse(client, 200, "OK", "application/json", oss.str());
        return;
    }

    // 8. Recent search history
    if (method == "GET" && path == "/api/history") {
        string body = "{\"history\":" + historyToJsonArray(history) + "}";
        sendResponse(client, 200, "OK", "application/json", body);
        return;
    }

    // 9. Save dictionary to saved.txt
    if (method == "POST" && path == "/api/save") {
        bool ok = trie.saveToFile(SAVE_FILE);
        ostringstream oss;
        oss << "{\"ok\":" << (ok ? "true" : "false")
            << ",\"file\":\"" << jsonEscape(SAVE_FILE) << "\"}";
        sendResponse(client, 200, "OK", "application/json", oss.str());
        return;
    }

    sendResponse(client, 404, "Not Found", "application/json", "{\"error\":\"Not found\"}");
}

int main(int argc, char* argv[]) {
    int port = (argc > 1 && atoi(argv[1]) > 0) ? atoi(argv[1]) : DEFAULT_PORT;

    AutocompleteTrie trie;
    SearchHistory history;

    string sourceFile = SAVE_FILE;
    int loaded = trie.loadFromFile(SAVE_FILE);
    if (loaded >= 0) {
        cout << "Loaded " << loaded << " words from " << SAVE_FILE << "\n";
    } else {
        sourceFile = DICT_FILE;
        loaded = trie.loadFromFile(DICT_FILE);
        if (loaded < 0) {
            cout << "Could not open " << DICT_FILE << "\n";
            return 1;
        }
        cout << "Loaded " << loaded << " words from " << DICT_FILE << "\n";
    }

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "WSAStartup failed.\n";
        return 1;
    }
#endif

    SocketType serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock == INVALID_SOCK) {
        cerr << "Failed to create socket.\n";
        return 1;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1
    addr.sin_port = htons(static_cast<unsigned short>(port));

    if (bind(serverSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        cerr << "Failed to bind port " << port << ". Try another port, e.g.: server.exe 8085\n";
        CLOSE_SOCKET(serverSock);
        return 1;
    }

    if (listen(serverSock, 16) < 0) {
        cerr << "Failed to listen on port " << port << ".\n";
        CLOSE_SOCKET(serverSock);
        return 1;
    }

    cout << "Autocomplete Web UI running at http://localhost:" << port << "\n";
    cout << "Press Ctrl+C to stop.\n";

    while (true) {
        SocketType client = accept(serverSock, nullptr, nullptr);
        if (client == INVALID_SOCK) continue;
        handleClient(client, trie, history, loaded, sourceFile);
        CLOSE_SOCKET(client);
    }

    CLOSE_SOCKET(serverSock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
