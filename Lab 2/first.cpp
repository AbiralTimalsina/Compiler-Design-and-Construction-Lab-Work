#include <iostream>
#include <map>
#include <set>
#include <vector>
#include <sstream>

using namespace std;

map<char, vector<string>> grammar;
map<char, set<char>> firstSet;
set<char> visited;

bool isTerminal(char c) {
    return !isupper(c) && c != '#';
}

void computeFirst(char symbol) {
    // Avoid recomputation
    if (visited.count(symbol)) return;
    visited.insert(symbol);

    for (const string& prod : grammar[symbol]) {
        if (prod == "#") { // epsilon
            firstSet[symbol].insert('#');
        } else {
            for (size_t i = 0; i < prod.size(); ++i) {
                char ch = prod[i];
                if (isTerminal(ch)) {
                    firstSet[symbol].insert(ch);
                    break;
                } else {
                    computeFirst(ch);
                    bool hasEpsilon = false;
                    for (char f : firstSet[ch]) {
                        if (f == '#') hasEpsilon = true;
                        else firstSet[symbol].insert(f);
                    }
                    if (!hasEpsilon) break;
                    if (i == prod.size() - 1) firstSet[symbol].insert('#');
                }
            }
        }
    }
}

int main() {
    int n;
    cout << "Enter number of productions: ";
    cin >> n;
    cin.ignore();

    cout << "Enter productions (e.g. E->TR):\n";
    for (int i = 0; i < n; ++i) {
        string line;
        getline(cin, line);
        char lhs = line[0];
        string rhs = line.substr(3);
        stringstream ss(rhs);
        string prod;
        while (getline(ss, prod, '|')) {
            grammar[lhs].push_back(prod);
        }
    }

    for (const auto& entry : grammar) {
        char nonTerminal = entry.first;
        computeFirst(nonTerminal);
    }

    cout << "\nFirst sets:\n";
    for (const auto& entry : firstSet) {
        cout << "First(" << entry.first << ") = { ";
        for (char c : entry.second) {
            cout << c << " ";
        }
        cout << "}\n";
    }
    return 0;
}