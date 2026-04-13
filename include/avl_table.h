#ifndef AVL_TABLE_H
#define AVL_TABLE_H

#include <string>
#include "polinom.h"

// Узел AVL-дерева
struct TreeNode {
    std::string key;
    Polinom polinom;
    TreeNode* left;
    TreeNode* right;
    int height;
    
    TreeNode(std::string k, Polinom p) {
        key = k;
        polinom = p;
        left = nullptr;
        right = nullptr;
        height = 1;
    }
};

class AVLTable {
private:
    TreeNode* root;
    int operCount;  
    
    // Вспомогательные функции
    int getHeight(TreeNode* node);
    int getBalance(TreeNode* node);
    TreeNode* rotateRight(TreeNode* y);
    TreeNode* rotateLeft(TreeNode* x);
    TreeNode* insertNode(TreeNode* node, std::string key, Polinom pol);
    TreeNode* deleteNode(TreeNode* node, std::string key);
    TreeNode* findMin(TreeNode* node);
    void clearTree(TreeNode* node);
    
public:
    AVLTable();
    ~AVLTable();
    
    void insert(std::string key, Polinom pol);
    bool find(std::string key, Polinom& result);
    bool remove(std::string key);
    
    int getOperations() { return operCount; }
    void resetOperations() { operCount = 0; }
};

#endif
