
#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <queue>
#include <string>
using namespace std;

// Node for syntax tree
struct Node
{
    char val;
    Node *left, *right;
    int pos; // position for leaves
    bool nullable;
    set<int> firstpos, lastpos;
    Node(char v) : val(v), left(nullptr), right(nullptr), pos(-1), nullable(false) {}
};

// Helper to build syntax tree for (a+b)*abb#
// This is a hardcoded tree for (a+b)*abb#
//      .
//     / \
//    *   .
//   /   / \
//  +   a   .
//  / \     / \
//a   b   b  #

struct SyntaxTree
{
    Node *root;
    vector<Node *> leaves; // indexed by position-1
    map<int, set<int>> followpos;
    SyntaxTree()
    {
        // Build tree for (a+b)*abb#
        // Leaf positions: a1, b2, a3, b4, b5, #6
        int pos = 1;
        Node *a1 = new Node('a');
        a1->pos = pos++;
        Node *b2 = new Node('b');
        b2->pos = pos++;
        Node *plus = new Node('+');
        plus->left = a1;
        plus->right = b2;
        Node *star = new Node('*');
        star->left = plus;
        Node *a3 = new Node('a');
        a3->pos = pos++;
        Node *b4 = new Node('b');
        b4->pos = pos++;
        Node *b5 = new Node('b');
        b5->pos = pos++;
        Node *dot2 = new Node('.');
        dot2->left = b4;
        dot2->right = b5;
        Node *dot1 = new Node('.');
        dot1->left = a3;
        dot1->right = dot2;
        Node *hash = new Node('#');
        hash->pos = pos++;
        Node *dot3 = new Node('.');
        dot3->left = dot1;
        dot3->right = hash;
        Node *root = new Node('.');
        root->left = star;
        root->right = dot3;
        this->root = root;
        // Collect leaves
        leaves.resize(6, nullptr);
        leaves[a1->pos - 1] = a1;
        leaves[b2->pos - 1] = b2;
        leaves[a3->pos - 1] = a3;
        leaves[b4->pos - 1] = b4;
        leaves[b5->pos - 1] = b5;
        leaves[hash->pos - 1] = hash;
    }
};

// Compute nullable, firstpos, lastpos
void compute_nullable_first_last(Node *n)
{
    if (!n)
        return;
    if (!n->left && !n->right)
    {
        n->nullable = false;
        n->firstpos = {n->pos};
        n->lastpos = {n->pos};
        return;
    }
    compute_nullable_first_last(n->left);
    compute_nullable_first_last(n->right);
    if (n->val == '+')
    {
        n->nullable = n->left->nullable || n->right->nullable;
        n->firstpos = n->left->firstpos;
        n->firstpos.insert(n->right->firstpos.begin(), n->right->firstpos.end());
        n->lastpos = n->left->lastpos;
        n->lastpos.insert(n->right->lastpos.begin(), n->right->lastpos.end());
    }
    else if (n->val == '.')
    {
        n->nullable = n->left->nullable && n->right->nullable;
        n->firstpos = n->left->firstpos;
        if (n->left->nullable)
            n->firstpos.insert(n->right->firstpos.begin(), n->right->firstpos.end());
        n->lastpos = n->right->lastpos;
        if (n->right->nullable)
            n->lastpos.insert(n->left->lastpos.begin(), n->left->lastpos.end());
    }
    else if (n->val == '*')
    {
        n->nullable = true;
        n->firstpos = n->left->firstpos;
        n->lastpos = n->left->lastpos;
    }
}

// Compute followpos
void compute_followpos(Node *n, map<int, set<int>> &followpos)
{
    if (!n)
        return;
    if (n->val == '.')
    {
        for (int i : n->left->lastpos)
            for (int j : n->right->firstpos)
                followpos[i].insert(j);
    }
    else if (n->val == '*')
    {
        for (int i : n->lastpos)
            for (int j : n->firstpos)
                followpos[i].insert(j);
    }
    compute_followpos(n->left, followpos);
    compute_followpos(n->right, followpos);
}

// DFA state
struct DFAState
{
    set<int> positions;
    bool is_final;
    map<char, int> transitions; // char -> state id
};

class DirectDFA
{
    vector<DFAState> states;
    map<set<int>, int> state_ids;
    SyntaxTree tree;

public:
    DirectDFA()
    {
        // Build syntax tree and followpos
        compute_nullable_first_last(tree.root);
        compute_followpos(tree.root, tree.followpos);
        // Build DFA
        queue<set<int>> q;
        set<int> start = tree.root->firstpos;
        q.push(start);
        state_ids[start] = 0;
        states.push_back({start, false, {}});
        while (!q.empty())
        {
            set<int> curr = q.front();
            q.pop();
            int curr_id = state_ids[curr];
            map<char, set<int>> move;
            for (int p : curr)
            {
                char c = tree.leaves[p - 1]->val;
                if (c == 'a' || c == 'b' || c == '#')
                    move[c].insert(tree.followpos[p].begin(), tree.followpos[p].end());
            }
            for (auto &kv : move)
            {
                if (kv.first == '#')
                    continue;
                if (state_ids.count(kv.second) == 0)
                {
                    int nid = states.size();
                    state_ids[kv.second] = nid;
                    bool is_final = false;
                    for (int p : kv.second)
                        if (tree.leaves[p - 1]->val == '#')
                            is_final = true;
                    states.push_back({kv.second, is_final, {}});
                    q.push(kv.second);
                }
                states[curr_id].transitions[kv.first] = state_ids[kv.second];
            }
            // Mark final state
            for (int p : curr)
                if (tree.leaves[p - 1]->val == '#')
                    states[curr_id].is_final = true;
        }
    }

    bool test(const string &input)
    {
        int curr = 0;
        for (char c : input)
        {
            if (states[curr].transitions.count(c) == 0)
                return false;
            curr = states[curr].transitions[c];
        }
        // After input, check if we can take #
        if (states[curr].transitions.count('#'))
            curr = states[curr].transitions['#'];
        return states[curr].is_final;
    }
};

int main()
{
    DirectDFA dfa;
    string input;
    cout << "Enter a string (only a and b): ";
    cin >> input;
    if (dfa.test(input))
        cout << input << " is accepted." << endl;
    else
        cout << input << " is rejected." << endl;
    return 0;
}