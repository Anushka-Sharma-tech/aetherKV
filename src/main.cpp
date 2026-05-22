#include <iostream>
#include <string>
#include <sstream>
#include <vector>
using namespace std;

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

        // System commands will be added layer by layer
        cout << "(unknown command: " << cmd << ")\n";
    }
    return 0;
}
