/************************************************************
 * Project:   CS 300 Project Two
 * Author:    Scott King
 * Course:    Southern New Hampshire University (CS 300)
 * Date:      08-11-2025
 *
 * Overview:
 *   Command line program for academic advisors at ABCU.
 *   Loads course data from a CSV file into a Binary Search Tree (BST),
 *   prints a sorted course list and shows information for a single
 *   course on request.
 *
 * How this reflects Project One pseudocode (mapping):
 *   - loadCoursesBST(filePath, bst)
 *       ↳ Implements: “Load Courses BST” (read file, parse, create Course,
 *         insert into BST)
 *   - searchCourse(bst, courseNumber)
 *       ↳ Implements: “Search Course BST” (find node, print number/title,
 *         print prerequisites or ‘None’)
 *   - printCourseList(bst)
 *       ↳ Implements: “BST Print List” (in order traversal for alphanumeric)
 *   - Menu loop
 *       ↳ Implements: Menu Pseudocode (Options 1, 2, 3, 9)
 *
 * Notes:
 *   - All course numbers and prerequisites are converted to uppercase so
 *     the user can search without worrying about letter case.
 *   - Prerequisites are printed as course numbers (matches the sample output).
 *     If titles are needed later, that could be added pretty easily.
 *   - Everything is in this one .cpp file, no outside CSV libraries used.
 ************************************************************/

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>

using namespace std;

/* ------- Small string helpers (trim and uppercase) ------- */

// Trim whitespace from both ends (just enough for CSV fields and input lines)
static inline string trim(const string& s) {
    const string ws = " \t\r\n";
    size_t start = s.find_first_not_of(ws);
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(ws);
    return s.substr(start, end - start + 1);
}

// Uppercase in place so “csci200” → “CSCI200”
static inline void toUpperInPlace(string& s) {
    for (char& c : s) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
}

/* ---------- Course model (matches Project One) ---------- */

struct Course {
    string number;          // e.g., "CSCI200"
    string title;           // e.g., "Data Structures"
    vector<string> prereqs; // e.g., {"CSCI100", "CSCI101"}
};

/* ---------- BST Node & Tree (ordered by Course.number) ---------- */

struct Node {
    Course data;
    Node* left;
    Node* right;
    explicit Node(const Course& c) : data(c), left(nullptr), right(nullptr) {}
};

class CourseBST {
public:
    CourseBST() : root(nullptr) {}
    ~CourseBST() { destroy(root); }

    void clear() { destroy(root); root = nullptr; }

    // Insert (or update if key already exists)
    void insert(const Course& c) { root = insertRec(root, c); }

    // Find a course by number; returns nullptr if not found
    const Course* find(const string& number) const {
        Node* cur = root;
        while (cur) {
            if (number == cur->data.number) return &cur->data;
            cur = (number < cur->data.number) ? cur->left : cur->right;
        }
        return nullptr;
    }

    // In order print: naturally sorted by courseNumber
    void printInOrder() const { printInOrderRec(root); }

    bool empty() const { return root == nullptr; }

private:
    Node* root;

    static Node* insertRec(Node* node, const Course& c) {
        if (!node) return new Node(c);
        if (c.number < node->data.number) node->left = insertRec(node->left, c);
        else if (c.number > node->data.number) node->right = insertRec(node->right, c);
        else {
            // Duplicate: update title/prereqs (behaves like “upsert”)
            node->data.title = c.title;
            node->data.prereqs = c.prereqs;
        }
        return node;
    }

    static void printInOrderRec(Node* node) {
        if (!node) return;
        printInOrderRec(node->left);
        cout << node->data.number << ", " << node->data.title << "\n";
        printInOrderRec(node->right);
    }

    static void destroy(Node* node) {
        if (!node) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }
};

/* ---------- CSV parsing (simple, no external libs) ---------- */

// Split a CSV line on commas, trimming each token
static vector<string> splitCSV(const string& line) {
    vector<string> out;
    string token;
    stringstream ss(line);
    while (getline(ss, token, ',')) out.push_back(trim(token));
    return out;
}

/* ------------------------------------------------------------------
   loadCoursesBST(filePath, bst)
   - open file
   - for each line: split into tokens
     - tokens[0] = courseNumber
     - tokens[1] = courseTitle
     - tokens[2..] = prerequisites (0 or more)
   - create Course, insert into BST
------------------------------------------------------------------- */
bool loadCoursesBST(const string& filePath, CourseBST& bst) {
    ifstream in(filePath);
    if (!in.is_open()) {
        cerr << "Error: Could not open file '" << filePath << "'.\n";
        return false;
    }

    string line;
    size_t lineNo = 0;
    while (getline(in, line)) {
        ++lineNo;
        line = trim(line);
        if (line.empty()) continue;

        vector<string> tok = splitCSV(line);
        if (tok.size() < 2) {
            // Gracefully skip malformed rows, but let the user know
            cerr << "Warning (line " << lineNo << "): Not enough fields. Skipping.\n";
            continue;
        }

        Course c;
        c.number = tok[0];
        toUpperInPlace(c.number);  // normalize for consistent search

        c.title = tok[1];          // keep original case for display

        // Remaining tokens are prerequisites (normalize to uppercase)
        for (size_t i = 2; i < tok.size(); ++i) {
            string pre = tok[i];
            toUpperInPlace(pre);
            if (!pre.empty()) c.prereqs.push_back(pre);
        }

        bst.insert(c);
    }

    return true;
}

/* ------------------------------------------------------------------
   searchCourse(bst, courseNumber)
   - find the node
   - print "COURSE, Title"
   - print prerequisites as course numbers AND titles 
------------------------------------------------------------------- */
static void searchCourse(const CourseBST& bst, const string& rawCourseNumber) {
    string code = trim(rawCourseNumber);
    toUpperInPlace(code);

    const Course* c = bst.find(code);
    if (!c) {
        cout << "Course not found.\n\n";
        return;
    }

    cout << c->number << ", " << c->title << "\n";
    if (c->prereqs.empty()) {
        cout << "Prerequisites: None\n\n";
    }
    else {
        cout << "Prerequisites: ";
        for (size_t i = 0; i < c->prereqs.size(); ++i) {
            const string& preNum = c->prereqs[i];
            const Course* pre = bst.find(preNum);
            if (pre) {
                cout << pre->number << " - " << pre->title;
            }
            else {
                // If the prereq wasn’t found in the tree, print the number we have
                cout << preNum;
            }
            if (i + 1 < c->prereqs.size()) cout << ", ";
        }
        cout << "\n\n";
    }
}

/* ------------------------------------------------------------------
   printCourseList(bst)
   - in order traversal prints alphanumeric by course number
------------------------------------------------------------------- */
static void printCourseList(const CourseBST& bst) {
    cout << "Here is a sample schedule:\n\n";
    bst.printInOrder();
    cout << "\n";
}

/* ------------------------------- Main Menu Loop -------------------------------

   Implements Project One “Menu Pseudocode”

   1. Load Courses      -> prompts for file and calls loadCoursesBST
   2. Print Course List -> sorted list via in-order traversal
   3. Print Course      -> prompts for a course number and prints info
   9. Exit

   Extra touches:
   - Helpful messages if user tries to use 2/3 before 1 (not loaded yet)
   - Clear message for invalid options
   - Robust input handling with getline
------------------------------------------------------------------------------- */
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    CourseBST bst;
    bool loaded = false;

    cout << "Welcome to the course planner.\n\n";

    while (true) {
        cout << "1. Load Data Structure.\n";
        cout << "2. Print Course List.\n";
        cout << "3. Print Course.\n";
        cout << "9. Exit\n\n";
        cout << "What would you like to do? ";

        string choice;
        if (!getline(cin, choice)) break;
        choice = trim(choice);
        cout << "\n";

        if (choice == "1") {
            cout << "Enter file name: ";
            string filePath;
            if (!getline(cin, filePath)) { cout << "\n"; continue; }
            filePath = trim(filePath);
            cout << "\n";

            // Support multiple loads in one run: clear old data first
            bst.clear();
            loaded = loadCoursesBST(filePath, bst);

        }
        else if (choice == "2") {
            if (!loaded) {
                cout << "Please load the data structure first.\n\n";
                continue;
            }
            printCourseList(bst);

        }
        else if (choice == "3") {
            if (!loaded) {
                cout << "Please load the data structure first.\n\n";
                continue;
            }
            cout << "What course do you want to know about? ";
            string code;
            if (!getline(cin, code)) { cout << "\n"; continue; }
            cout << "\n";
            searchCourse(bst, code);

        }
        else if (choice == "9") {
            cout << "Thank you for using the course planner!\n";
            break;

        }
        else {
            //  “error message when input is out of range”
            cout << choice << " is not a valid option.\n\n";
        }
    }

    return 0;
}

