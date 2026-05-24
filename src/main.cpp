#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <chrono>

using namespace std;
using namespace std::chrono;

// ─── Global State Layers ─────────────────────────────────────────────────────
unordered_map<string, string> store;
unordered_map<string, long long> expiryMap; // Maps keys to absolute UNIX epoch expiration times

// ─── Temporal Utilities ──────────────────────────────────────────────────────
vector<string> parse(const string& input) {
    vector<string> tokens;
    stringstream ss(input);
    string word;
    while (ss >> word) tokens.push_back(word);
    return tokens;
}

// Returns current Unix timestamp in seconds
long long now() {
    return duration_cast<seconds>(
        system_clock::now().time_since_epoch()
    ).count();
}

// Lazy Deletion Guard: Evaluates temporal state and flushes expired allocations
bool isExpired(const string& key) {
    if (expiryMap.count(key) == 0) return false;
    if (now() >= expiryMap[key]) {
        store.erase(key);
        expiryMap.erase(key);
        return true;
    }
    return false;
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

        // 1. SET Command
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
                expiryMap.erase(tokens[1]); // Clear any existing TTL on overwrite
                cout << "OK\n";
            }
        }
        // 2. GET Command: Evaluates expiration boundary before access execution
        else if (cmd == "GET" || cmd == "get") {
            if (tokens.size() < 2) {
                cout << "Usage: GET <key>\n";
            } else {
                string key = tokens[1];
                if (store.count(key) == 0 || isExpired(key)) {
                    cout << "(nil)\n";
                } else {
                    cout << store[key] << "\n";
                }
            }
        }
        // 3. DEL Command
        else if (cmd == "DEL" || cmd == "del") {
            if (tokens.size() < 2) {
                cout << "Usage: DEL <key>\n";
            } else if (store.count(tokens[1]) == 0 || isExpired(tokens[1])) {
                cout << "(nil) – key not found\n";
            } else {
                store.erase(tokens[1]);
                expiryMap.erase(tokens[1]);
                cout << "OK\n";
            }
        }
        // 4. TTL Command: Assign operational lifetime limits
        else if (cmd == "TTL" || cmd == "ttl") {
            if (tokens.size() < 3) {
                cout << "Usage: TTL <key> <seconds>\n";
            } else if (store.count(tokens[1]) == 0 || isExpired(tokens[1])) {
                cout << "(nil) – key doesn't exist\n";
            } else {
                long long seconds = stoll(tokens[2]);
                expiryMap[tokens[1]] = now() + seconds;
                cout << "OK (expires in " << seconds << "s)\n";
            }
        }
        // 5. TTLCHECK Command: Calculate remaining baseline delta offsets
        else if (cmd == "TTLCHECK" || cmd == "ttlcheck") {
            if (tokens.size() < 2) {
                cout << "Usage: TTLCHECK <key>\n";
            } else {
                string key = tokens[1];
                if (store.count(key) == 0 || isExpired(key)) {
                    cout << "(nil)\n";
                } else if (expiryMap.count(key) == 0) {
                    cout << "-1 (no expiry set)\n";
                } else {
                    long long remaining = expiryMap[key] - now();
                    cout << remaining << " seconds remaining\n";
                }
            }
        }
        // 6. KEYS Command
        else if (cmd == "KEYS" || cmd == "keys") {
            // Sweep expired nodes out of current tracking view first
            vector<string> validKeys;
            for (const auto& pair : store) {
                if (!isExpired(pair.first)) validKeys.push_back(pair.first);
            }
            if (validKeys.empty()) {
                cout << "(empty)\n";
            } else {
                int i = 1;
                for (const auto& k : validKeys) {
                    cout << i++ << ") " << k << "\n";
                }
            }
        }
        else {
            cout << "(unknown command: " << cmd << ")\n";
        }
    }
    return 0;
}
