#include <iostream>
#include <map>
#include <set>
#include <vector>
#include <stack>
#include <sstream>
using namespace std;

// Grammar (after left recursion removal)
map<string, vector<vector<string>>> grammar = {
    {"E", {{"T", "E'"} }},
    {"E'", {{"+", "T", "E'"}, {"eps"}}},
    {"T", {{"F", "T'"}}},
    {"T'", {{"*", "F", "T'"}, {"eps"}}},
    {"F", {{"(", "E", ")"}, {"id"}}}
};

map<string, set<string>> first, follow;
map<string, map<string, vector<string>>> parseTable;
string startSymbol = "E";
vector<string> terminals = {"+", "*", "(", ")", "id", "$"};

bool isTerminal(string symbol) {
    return symbol == "+" || symbol == "*" || symbol == "(" || symbol == ")" || symbol == "id" || symbol == "$";
}

// Function to compute FIRST set
set<string> getFirst(string symbol) {
    if (first.count(symbol)) return first[symbol];

    set<string> result;
    if (isTerminal(symbol)) {
        result.insert(symbol);
        return first[symbol] = result;
    }

    for (auto production : grammar[symbol]) {
        if (production[0] == "eps") result.insert("eps");
        else {
            for (auto s : production) {
                set<string> firstS = getFirst(s);
                result.insert(firstS.begin(), firstS.end());
                if (firstS.find("eps") == firstS.end()) break;
            }
        }
    }
    return first[symbol] = result;
}

// Function to compute FOLLOW set
void computeFollow() {
    follow[startSymbol].insert("$");

    bool changed;
    do {
        changed = false;
        for (auto &rule : grammar) {
            string A = rule.first;
            for (auto production : rule.second) {
                for (int i = 0; i < production.size(); ++i) {
                    string B = production[i];
                    if (!isTerminal(B)) {
                        set<string> followB = follow[B];
                        set<string> firstBeta;
                        
                        if (i + 1 < production.size()) {
                            firstBeta = getFirst(production[i + 1]);
                        } else {
                            firstBeta.insert("eps");
                        }

                        for (auto f : firstBeta) {
                            if (f != "eps" && follow[B].insert(f).second) changed = true;
                        }

                        if (firstBeta.find("eps") != firstBeta.end() || i + 1 == production.size()) {
                            for (auto f : follow[A]) {
                                if (follow[B].insert(f).second) changed = true;
                            }
                        }
                    }
                }
            }
        }
    } while (changed);
}

// Build parse table
void buildParseTable() {
    for (auto &rule : grammar) {
        string A = rule.first;
        for (auto production : rule.second) {
            set<string> firstAlpha;
            if (production[0] == "eps") firstAlpha.insert("eps");
            else {
                for (auto s : production) {
                    set<string> tempFirst = getFirst(s);
                    firstAlpha.insert(tempFirst.begin(), tempFirst.end());
                    if (tempFirst.find("eps") == tempFirst.end()) break;
                }
            }

            for (auto terminal : firstAlpha) {
                if (terminal != "eps")
                    parseTable[A][terminal] = production;
            }

            if (firstAlpha.find("eps") != firstAlpha.end()) {
                for (auto terminal : follow[A]) {
                    parseTable[A][terminal] = production;
                }
            }
        }
    }
}

// Parse input using LL(1) table
bool parseInput(vector<string> input) {
    stack<string> st;
    st.push("$");
    st.push(startSymbol);

    int index = 0;
    cout << "Parsing Steps:\n";
    while (!st.empty()) {
        string top = st.top(); st.pop();
        string current = input[index];

        cout << "Stack top: " << top << ", Current input: " << current << "\n";

        if (top == "eps") continue;
        if (isTerminal(top)) {
            if (top == current) index++;
            else return false;
        } else {
            if (parseTable[top].count(current)) {
                vector<string> production = parseTable[top][current];
                for (int i = production.size() - 1; i >= 0; i--) st.push(production[i]);
            } else return false;
        }
    }
    return index == input.size();
}

// Tokenize input string
vector<string> tokenize(string str) {
    vector<string> tokens;
    istringstream iss(str);
    string token;
    while (iss >> token) tokens.push_back(token);
    tokens.push_back("$");
    return tokens;
}

int main() {
    // Compute FIRST sets
    for (auto rule : grammar) getFirst(rule.first);

    // Compute FOLLOW sets
    computeFollow();

    // Display FIRST sets
    cout << "FIRST Sets:\n";
    for (auto f : first) {
        cout << "FIRST(" << f.first << ") = { ";
        for (auto x : f.second) cout << x << " ";
        cout << "}\n";
    }

    // Display FOLLOW sets
    cout << "\nFOLLOW Sets:\n";
    for (auto f : follow) {
        cout << "FOLLOW(" << f.first << ") = { ";
        for (auto x : f.second) cout << x << " ";
        cout << "}\n";
    }

    // Build LL(1) Table
    buildParseTable();

    // Display Parse Table
    cout << "\nLL(1) Parse Table:\n";
    for (auto &row : parseTable) {
        for (auto &col : row.second) {
            cout << row.first << " , " << col.first << " -> ";
            for (auto s : col.second) cout << s << " ";
            cout << "\n";
        }
    }

    // Input string
    string input = "id * id + id";
    vector<string> tokens = tokenize(input);
    cout << "\nParsing Input: " << input << "\n";

    if (parseInput(tokens)) cout << "\nInput accepted by LL(1) parser.\n";
    else cout << "\nInput rejected.\n";

    return 0;
}
