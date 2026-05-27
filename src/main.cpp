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

// ─── Utilities ───────────────────────────────────────────────────────────────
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
void saveToFile() {
    ofstream file(DB_FILE);
    if (!file.is_open()) { 
        cerr << "Error writing to " << DB_FILE << "\n"; 
        return; 
    }
    int count = 0;
    for (auto& pair : store) {
        string key = pair.first;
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

void loadFromFile() {
    ifstream file(DB_FILE);
    if (!file.is_open()) return;

    string line, currentKey, currentValue;
    long long currentExpiry = -1;

    while (getline(file, line)) {
        if (line == "---") {
            if (!currentKey.empty()) {
                if (currentExpiry == -1 || currentExpiry > now()) {
                    store[currentKey] = currentValue;
                    if (currentExpiry != -1) {
                        expiryMap[currentKey] = currentExpiry;
                    }
                }
            }
            currentKey = ""; currentValue = ""; currentExpiry = -1;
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

// ─── Main Loop ───────────────────────────────────────────────────────────────
int main() {
    loadFromFile();

    string input;
    cout << "AetherKV Engine Initialized. Type HELP for commands\n";

    while (true) {
        cout << "aetherKV> ";
        getline(cin, input);

        if (cin.eof() || input == "exit" || input == "EXIT") {
            saveToFile(); 
            cout << "Exiting AetherKV. Goodbye!\n";
            break;
        }
        if (input.empty()) continue;

        vector<string> tokens = parse(input);
        string cmd = tokens[0];

        // 1. SET Command (Upgrade 3: Recombines slice arrays for safe multi-word values)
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
        // 7. COUNT Command
        else if (cmd == "COUNT" || cmd == "count") {
            cout << store.size() << " keys in store\n";
        }
        // 8. FLUSH Command
        else if (cmd == "FLUSH" || cmd == "flush") {
            store.clear();
            expiryMap.clear();
            cout << "OK — all keys deleted\n";
        }
        // 9. SAVE Command
        else if (cmd == "SAVE" || cmd == "save") {
            saveToFile();
        }
        // 10. BENCH Command
        else if (cmd == "BENCH" || cmd == "bench") {
            int n = 100000;
            auto start = system_clock::now();
            for (int i = 0; i < n; i++) {
                store["bench_key_" + to_string(i)] = "value_" + to_string(i);
            }
            auto end = system_clock::now();
            long long ms = duration_cast<milliseconds>(end - start).count();
            cout << "Inserted " << n << " keys in " << ms << "ms\n";
            
            for (int i = 0; i < n; i++) store.erase("bench_key_" + to_string(i));
        }
        // 11. HELP Command
        else if (cmd == "HELP" || cmd == "help") {
            cout << "\nAetherKV — Persistent Key-Value Store\n\n";
            cout << "Commands:\n";
            cout << "  SET <key> <value>      store a value (supports multi-word strings)\n";
            cout << "  GET <key>              retrieve a value\n";
            cout << "  DEL <key>              delete a key\n";
            cout << "  TTL <key> <seconds>    set expiry on a key\n";
            cout << "  TTLCHECK <key>         see seconds remaining\n";
            cout << "  KEYS                   list all keys\n";
            cout << "  COUNT                  number of keys stored\n";
            cout << "  FLUSH                  delete all keys\n";
            cout << "  SAVE                   persist data to disk\n";
            cout << "  BENCH                  run 100,000 write operations test\n";
            cout << "  HELP                   show this menu\n";
            cout << "  exit                   quit\n\n";
        }
        else {
            cout << "(unknown command — type HELP)\n";
        }
    }
    return 0;
}
