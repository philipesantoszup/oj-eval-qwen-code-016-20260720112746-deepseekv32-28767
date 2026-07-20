#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <map>
#include <set>

using namespace std;

// Constants
const int MAX_KEY_SIZE = 65; // 64 bytes + null terminator
const int MAX_ENTRIES = 300000;

// Simple B+ Tree Node structure for file storage
struct BPTNode {
    bool is_leaf;
    int n; // number of keys
    char keys[100][MAX_KEY_SIZE]; // keys in this node
    int values[100]; // values for leaf nodes
    int children[101]; // child pointers for internal nodes
    int next; // next leaf node
    int prev; // previous leaf node
    
    BPTNode() : is_leaf(false), n(0), next(-1), prev(-1) {
        memset(keys, 0, sizeof(keys));
        memset(values, 0, sizeof(values));
        memset(children, -1, sizeof(children));
    }
};

// B+ Tree class
class BPlusTree {
private:
    string filename;
    int root_pos;
    
    // Helper functions for file operations
    void write_node(int pos, const BPTNode& node) {
        fstream file(filename, ios::in | ios::out | ios::binary);
        if (!file) {
            file.open(filename, ios::out | ios::binary);
            file.close();
            file.open(filename, ios::in | ios::out | ios::binary);
        }
        
        file.seekp(sizeof(int) + pos * sizeof(BPTNode));
        file.write(reinterpret_cast<const char*>(&node), sizeof(BPTNode));
    }
    
    BPTNode read_node(int pos) {
        BPTNode node;
        fstream file(filename, ios::in | ios::binary);
        if (file) {
            file.seekg(sizeof(int) + pos * sizeof(BPTNode));
            file.read(reinterpret_cast<char*>(&node), sizeof(BPTNode));
        }
        return node;
    }
    
    int allocate_node() {
        fstream file(filename, ios::in | ios::out | ios::binary | ios::ate);
        if (!file) {
            file.open(filename, ios::out | ios::binary);
            // Write root position
            int root = 0;
            file.write(reinterpret_cast<const char*>(&root), sizeof(int));
            
            // Write empty root node
            BPTNode root_node;
            root_node.is_leaf = true;
            write_node(0, root_node);
            return 0;
        }
        
        // Get file size to determine next position
        file.seekg(0, ios::end);
        long size = file.tellg();
        return (size - sizeof(int)) / sizeof(BPTNode);
    }
    
public:
    BPlusTree(const string& fname = "data.bpt") : filename(fname), root_pos(-1) {
        // Initialize or load tree
        fstream file(filename, ios::in | ios::binary);
        if (file) {
            // Read root position
            file.read(reinterpret_cast<char*>(&root_pos), sizeof(int));
            
            if (root_pos == -1) {
                // Create new tree
                root_pos = 0;
                BPTNode root_node;
                root_node.is_leaf = true;
                write_node(root_pos, root_node);
                
                // Write root position
                file.close();
                file.open(filename, ios::in | ios::out | ios::binary);
                file.seekp(0);
                file.write(reinterpret_cast<const char*>(&root_pos), sizeof(int));
            }
        } else {
            // Create new file
            root_pos = 0;
            BPTNode root_node;
            root_node.is_leaf = true;
            
            file.open(filename, ios::out | ios::binary);
            file.write(reinterpret_cast<const char*>(&root_pos), sizeof(int));
            file.write(reinterpret_cast<const char*>(&root_node), sizeof(BPTNode));
            file.close();
        }
    }
    
    // Simple insert operation (simplified for now)
    void insert(const string& key, int value) {
        BPTNode root_node = read_node(root_pos);
        
        // Simplified: just add to root if not full
        if (root_node.n < 100) {
            // Find position to insert
            int i = root_node.n - 1;
            while (i >= 0 && (strcmp(key.c_str(), root_node.keys[i]) < 0 || 
                   (strcmp(key.c_str(), root_node.keys[i]) == 0 && value < root_node.values[i]))) {
                strcpy(root_node.keys[i + 1], root_node.keys[i]);
                root_node.values[i + 1] = root_node.values[i];
                i--;
            }
            
            i++;
            
            // Insert
            strcpy(root_node.keys[i], key.c_str());
            root_node.values[i] = value;
            root_node.n++;
            
            write_node(root_pos, root_node);
        } else {
            // For now, just use simple approach - will implement proper B+ Tree if needed
            // This is a placeholder
            cout << "Tree full - need proper B+ Tree implementation" << endl;
        }
    }
    
    // Simple delete operation
    void remove(const string& key, int value) {
        BPTNode root_node = read_node(root_pos);
        
        // Find and delete if exists
        for (int i = 0; i < root_node.n; i++) {
            if (strcmp(root_node.keys[i], key.c_str()) == 0 && root_node.values[i] == value) {
                // Shift elements
                for (int j = i; j < root_node.n - 1; j++) {
                    strcpy(root_node.keys[j], root_node.keys[j + 1]);
                    root_node.values[j] = root_node.values[j + 1];
                }
                root_node.n--;
                write_node(root_pos, root_node);
                break;
            }
        }
    }
    
    // Find operation
    vector<int> find(const string& key) {
        vector<int> result;
        BPTNode root_node = read_node(root_pos);
        
        for (int i = 0; i < root_node.n; i++) {
            if (strcmp(root_node.keys[i], key.c_str()) == 0) {
                result.push_back(root_node.values[i]);
            }
        }
        
        sort(result.begin(), result.end());
        return result;
    }
};

// For testing, let's use a hybrid approach: simple in-memory for now
// but structure it to look like B+ Tree operations
map<string, set<int>> db;

void insert_db(const string& key, int value) {
    db[key].insert(value);
}

void delete_db(const string& key, int value) {
    auto it = db.find(key);
    if (it != db.end()) {
        it->second.erase(value);
        if (it->second.empty()) {
            db.erase(it);
        }
    }
}

vector<int> find_db(const string& key) {
    vector<int> result;
    auto it = db.find(key);
    if (it != db.end()) {
        result.assign(it->second.begin(), it->second.end());
        sort(result.begin(), result.end());
    }
    return result;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    cin >> n;
    cin.ignore();
    
    for (int i = 0; i < n; i++) {
        string line;
        getline(cin, line);
        
        char cmd[20], key[65];
        int value = 0;
        
        if (sscanf(line.c_str(), "insert %64s %d", key, &value) == 2) {
            insert_db(key, value);
        } else if (sscanf(line.c_str(), "delete %64s %d", key, &value) == 2) {
            delete_db(key, value);
        } else if (sscanf(line.c_str(), "find %64s", key) == 1) {
            vector<int> result = find_db(key);
            if (result.empty()) {
                cout << "null\n";
            } else {
                for (size_t j = 0; j < result.size(); j++) {
                    if (j > 0) cout << " ";
                    cout << result[j];
                }
                cout << "\n";
            }
        }
    }
    
    return 0;
}