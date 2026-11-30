#include "RedBlackTree.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace {
using Node = decltype(RedBlackTree().getRoot());

struct Balance {
    int minBlack;
    int maxBlack;
    int redEdges;
};

bool isRed(Node node) {
    return node && node->color == decltype(node->color)::Red;
}

Balance measureBalance(Node node) {
    if (!node) {
        return {1, 1, 0}; // Every missing child is a black leaf.
    }
    const Balance left = measureBalance(node->left);
    const Balance right = measureBalance(node->right);
    const bool red = isRed(node);
    return {
        min(left.minBlack, right.minBlack) + !red,
        max(left.maxBlack, right.maxBlack) + !red,
        left.redEdges + right.redEdges + (red && isRed(node->left))
            + (red && isRed(node->right))
    };
}

void drawTree(ostream& out, Node node, Node highlighted,
              const string& indent = "", const string& branch = "",
              bool lastChild = true) {
    if (!node) {
        out << indent << branch << "(empty)\n";
        return;
    }
    out << indent << branch << node->data << (isRed(node) ? " [R]" : " [B]");
    if (node == highlighted) {
        out << " <==";
    }
    out << '\n';
    const string childIndent = branch.empty()
        ? indent : indent + (lastChild ? "    " : "|   ");
    if (node->left) {
        drawTree(out, node->left, highlighted, childIndent, "+-L ", !node->right);
    }
    if (node->right) {
        drawTree(out, node->right, highlighted, childIndent, "+-R ");
    }
}

void capture(vector<string>& frames, RedBlackTree& tree,
             const string& description, Node highlighted = nullptr) {
    ostringstream out;
    out << description << '\n';
    Node root = tree.getRoot();
    drawTree(out, root, highlighted);
    const Balance balance = measureBalance(root);
    out << "Root: " << (!root ? "empty" : isRed(root) ? "red" : "black")
        << " | Red parent-child pairs: " << balance.redEdges
        << " | Black nodes per path: " << balance.minBlack;
    if (balance.minBlack != balance.maxBlack) {
        out << '-' << balance.maxBlack;
    }
    out << "\nSorted keys:";
    for (int key : tree.inOrder()) {
        out << ' ' << key;
    }
    out << '\n';
    frames.push_back(out.str());
}

void traceSearch(RedBlackTree& tree, int key, vector<string>& frames) {
    Node node = tree.getRoot();
    while (node && node->data != key) {
        const bool goLeft = key < node->data;
        capture(frames, tree, to_string(key) + (goLeft ? " < " : " > ")
            + to_string(node->data) + (goLeft ? ". Go left." : ". Go right."), node);
        node = goLeft ? node->left : node->right;
    }
    capture(frames, tree, node ? "Found " + to_string(key) + "."
                               : "No more nodes. Key not found.", node);
}

void showHelp() {
    cout << "\nHow to use the viewer\n"
              << "Enter a command below. Insert and delete show the starting tree first.\n"
              << "Use next to see each change or last to see the result.\n"
              << "Each new command uses the finished tree.\n\n"
              << "Commands\n"
              << "insert <key>   Add a key (duplicates allowed)\n"
              << "delete <key>   Remove one occurrence\n"
              << "search <key>   Show how the tree looks for a key\n"
              << "next / prev    Go forward or back one step\n"
              << "first / last   Jump to the start or end\n"
              << "show / help / quit\n"
              << "[R] means red, [B] means black. L and R mark left and right.\n"
              << "Paths run from the root to a missing child, which counts as black.\n"
              << "After balancing, all paths have the same black count and no red node has a red child.\n"
              << "Try insert 30, insert 10, insert 20, then step with next.\n";
}
} // namespace

int main() {
    vector<string> frames;
    RedBlackTree tree;
    tree.setTrace([&](const char* description) {
        capture(frames, tree, description);
    });
    capture(frames, tree, "Empty tree.");

    size_t step = 0;
    const auto show = [&] {
        cout << "\nStep " << step + 1 << '/' << frames.size() << '\n'
                  << frames[step];
    };
    cout << "Red-black tree visualization\n";
    showHelp();
    show();

    string line;
    while (cout << "\n> " && getline(cin, line)) {
        istringstream input(line);
        string command;
        if (!(input >> command)) {
            continue;
        }
        if (command == "insert" || command == "delete" || command == "search") {
            int key;
            string extra;
            if (!(input >> key) || input >> extra) {
                cout << "Enter one whole number, like " << command << " 20.\n";
                continue;
            }
            frames.clear();
            step = 0;
            if (command == "search") {
                traceSearch(tree, key, frames);
            } else {
                capture(frames, tree, "Before " + command + " " + to_string(key) + ".");
                if (command == "insert") {
                    tree.insert(key);
                    capture(frames, tree, "Inserted " + to_string(key) + ".");
                } else if (tree.search(key)) {
                    tree.deleteNode(tree.getRoot(), key);
                    capture(frames, tree, "Deleted " + to_string(key) + ".");
                } else {
                    capture(frames, tree, "Key not found.");
                }
            }
        } else if (command == "next") {
            step = min(step + 1, frames.size() - 1);
        } else if (command == "prev") {
            if (step > 0) {
                --step;
            }
        } else if (command == "first") {
            step = 0;
        } else if (command == "last") {
            step = frames.size() - 1;
        } else if (command == "help") {
            showHelp();
            continue;
        } else if (command == "quit") {
            break;
        } else if (command != "show") {
            cout << "Unknown command. Type help for the command list.\n";
            continue;
        }
        show();
    }

    tree.setTrace({});
    while (Node root = tree.getRoot()) {
        tree.deleteNode(root, root->data);
    }
}
