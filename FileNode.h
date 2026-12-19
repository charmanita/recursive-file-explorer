#ifndef FILENODE_H
#define FILENODE_H

#include <cstdint> // Used for larger file sizes.
#include <string>
#include <filesystem>
using namespace std;

struct Node
{
    string name;
    bool isDir;
    uintmax_t size;    // The sizes of files, not folders.
    Node *firstChild;  // head of folder's child list.
    Node *nextSibling; // next item in same folder.

    Node(const string &n, bool dir, int s = 0) : name(n), isDir(dir), size(s), firstChild(nullptr), nextSibling(nullptr) {}
};

Node *makeDir(const string &name);
Node *makeFile(const string &name, uintmax_t size);
string formatSize(uintmax_t bytes);
void addChild(Node *parent, Node *child);
uintmax_t totalSize(const Node *node);
void printTree(const Node *node, int depth);
void freeTree(Node *node);
Node *buildFromPath(const filesystem::path &p);
int search(const Node *node, const string &term, const string &path);
#endif // FILENODE_H