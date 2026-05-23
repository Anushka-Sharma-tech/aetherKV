#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <unordered_map>

using namespace std;

// ─── Global Volatile Memory Storage ──────────────────────────────────────────
unordered_map<string, string> store;

vector<string> parse(const string& input) {
    vector<string> tokens;
    stringstream ss(input);
    string word;
    while (ss >> word) tokens.push_back(word);
    return tokens;
}

int main() {
    string input;
    cout << "AetherKV Engine Initialized. Type HELP for commands\n";

    while (true) {
        cout << "aetherKV> ";
        getline(cin, input);

        if (cin.eof() || input == "exit" || input == "EXIT") {
            cout << "Exiting AetherKV. Goodbye!\n";
            break;
        }
        if (input.empty()) continue;

        vector<string> tokens = parse(input);
        string cmd = tokens[0];

        // 1. SET Command: Handles both single tokens and complex multi-word strings
        if (cmd == "SET" || cmd == "set") {
            if (tokens.size() < 3) {
                cout << "Usage: SET <key> <value>\n";
            } else {
                string value = "";
                for (size_t i = 2; i < tokens.size(); i++) {
                    if (i > 2) value += " ";
                    value += tokens[i];
                }
                store[tokens[1]] = value;
                cout << "OK\n";
            }
        }
        // 2. GET Command: High-speed constant-time lookup
        else if (cmd == "GET" || cmd == "get") {
            if (tokens.size() < 2) {
                cout << "Usage: GET <key>\n";
            } else if (store.count(tokens[1]) == 0) {
                cout << "(nil)\n";
            } else {
                cout << store[tokens[1]] << "\n";
            }
        }
        // 3. DEL Command: Memory clearance
        else if (cmd == "DEL" || cmd == "del") {
            if (tokens.size() < 2) {
                cout << "Usage: DEL <key>\n";
            } else if (store.count(tokens[1]) == 0) {
                cout << "(nil) – key not found\n";
            } else {
                store.erase(tokens[1]);
                cout << "OK\n";
            }
        }
        // 4. KEYS Command: Enumerate state profiles
        else if (cmd == "KEYS" || cmd == "keys") {
            if (store.empty()) {
                cout << "(empty)\n";
            } else {
                int i = 1;
                for (const auto& pair : store) {
                    cout << i++ << ") " << pair.first << "\n";
                }
            }
        }
        else {
            cout << "(unknown command: " << cmd << ")\n";
        }
    }
    return 0;
}
