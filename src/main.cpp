#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <chrono>

using namespace std;
using namespace std::chrono;

// ─── Global State Layers ─────────────────────────────────────────────────────
unordered_map<string, string> store;
unordered_map<string, long long> expiryMap;
const string DB_FILE = "store.db";

// ─── Temporal Utilities ──────────────────────────────────────────────────────
vector<string> parse(const string& input) {
    vector<string> tokens;
    stringstream ss(input);
    string word;
    while (ss >> word) tokens.push_back(word);
    return tokens;
}

long long now() {
    return duration_cast<seconds>(
        system_clock::now().time_since_epoch()
    ).count();
}

bool isExpired(const string& key) {
    if (expiryMap.count(key) == 0) return false;
    if (now() >= expiryMap[key]) {
        store.erase(key);
        expiryMap.erase(key);
        return true;
    }
    return false;
}

// ─── Persistence Layer ───────────────────────────────────────────────────────

// Serializes memory snapshot chunks out to physical disk configurations
void saveToFile() {
    ofstream file(DB_FILE);
    if (!file.is_open()) { 
        cerr << "Error writing to " << DB_FILE << "\n"; 
        return; 
    }
    int count = 0;
    for (auto& pair : store) {
        string key = pair.first;
        // Skip keys that have already expired to keep database clean
        if (isExpired(key)) continue;

        file << "KEY "    << key << "\n";
        file << "VALUE "  << pair.second << "\n";
        if (expiryMap.count(key) > 0) {
            file << "EXPIRY " << expiryMap[key] << "\n";
        } else {
            file << "EXPIRY -1\n";
        }
        file << "---\n";
        count++;
    }
    file.close();
    cout << "Saved " << count << " keys safely to " << DB_FILE << "\n";
}

// Hydrates raw file stream chunks back into volatile RAM maps on boot
void loadFromFile() {
    ifstream file(DB_FILE);
    if (!file.is_open()) return; // No file yet, fresh initial launch

    string line, currentKey, currentValue;
    long long currentExpiry = -1;

    while (getline(file, line)) {
        if (line == "---") {
            // End of one entry block boundary — load if valid and unexpired
            if (!currentKey.empty()) {
                if (currentExpiry == -1 || currentExpiry > now()) {
                    store[currentKey] = currentValue;
                    if (currentExpiry != -1) {
                        expiryMap[currentKey] = currentExpiry;
                    }
                }
            }
            // Reset block variables for next record stream
            currentKey = ""; 
            currentValue = ""; 
            currentExpiry = -1;
        }
        else if (line.substr(0, 4) == "KEY ")    currentKey   = line.substr(4);
        else if (line.substr(0, 6) == "VALUE ")  currentValue = line.substr(6);
        else if (line.substr(0, 7) == "EXPIRY ") currentExpiry = stoll(line.substr(7));
    }
    file.close();
    if (!store.empty()) {
        cout << "Loaded " << store.size() << " keys from " << DB_FILE << "\n";
    }
}

// ─── Main Interface Loop ─────────────────────────────────────────────────────
int main() {
    // Hydrate the memory footprint immediately on process initialization
    loadFromFile();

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
                expiryMap.erase(tokens[1]); 
                cout << "OK\n";
            }
        }
        // 2. GET Command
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
        // 4. TTL Command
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
        // 5. TTLCHECK Command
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
        // 7. SAVE Command: Manual system snapshot flusher
        else if (cmd == "SAVE" || cmd == "save") {
            saveToFile();
        }
        else {
            cout << "(unknown command: " << cmd << ")\n";
        }
    }
    return 0;
}
