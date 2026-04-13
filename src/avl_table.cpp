#include "avl_table.h"
#include <iostream>
#include <algorithm>
using namespace std;

AVLTable::AVLTable() {
    root = nullptr;
    operCount = 0;
}

AVLTable::~AVLTable() {
    clearTree(root);
}

void AVLTable::clearTree(TreeNode* node) {
    if (node == nullptr) {
        return;
    }
    
    clearTree(node->left);
    clearTree(node->right);
    delete node;
}

int AVLTable::getHeight(TreeNode* node) {
    if (node == nullptr) {
        return 0;
    }
    return node->height;
}

int AVLTable::getBalance(TreeNode* node) {
    if (node == nullptr) {
        return 0;
    }
    return getHeight(node->left) - getHeight(node->right);
}

TreeNode* AVLTable::rotateRight(TreeNode* y) {
    TreeNode* x = y->left;
    TreeNode* T2 = x->right;
    
    // Выполняем ротацию
    x->right = y;
    y->left = T2;
    
    // Обновляем высоты
    y->height = max(getHeight(y->left), getHeight(y->right)) + 1;
    x->height = max(getHeight(x->left), getHeight(x->right)) + 1;
    
    return x;
}

TreeNode* AVLTable::rotateLeft(TreeNode* x) {
    TreeNode* y = x->right;
    TreeNode* T2 = y->left;
    
    // Выполняем ротацию
    y->left = x;
    x->right = T2;
    
    // Обновляем высоты
    x->height = max(getHeight(x->left), getHeight(x->right)) + 1;
    y->height = max(getHeight(y->left), getHeight(y->right)) + 1;
    
    return y;
}

TreeNode* AVLTable::insertNode(TreeNode* node, string key, Polinom pol) {
    
    if (node == nullptr) {
        operCount++;
        return new TreeNode(key, pol);
    }
    
    operCount++;
    if (key < node->key) {
        node->left = insertNode(node->left, key, pol);
    } else if (key > node->key) {
        node->right = insertNode(node->right, key, pol);
    } else {
        // Ключ уже есть - обновляем полином
        node->polinom = pol;
        return node;
    }
    
    // Обновляем высоту
    node->height = 1 + max(getHeight(node->left), getHeight(node->right));
    
    // Проверяем баланс
    int balance = getBalance(node);
    
    
    if (balance > 1 && key < node->left->key) {
        return rotateRight(node);
    }
    
    
    if (balance < -1 && key > node->right->key) {
        return rotateLeft(node);
    }
    
    
    if (balance > 1 && key > node->left->key) {
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }
    
    
    if (balance < -1 && key < node->right->key) {
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }
    
    return node;
}

TreeNode* AVLTable::findMin(TreeNode* node) {
    while (node->left != nullptr) {
        node = node->left;
    }
    return node;
}

TreeNode* AVLTable::deleteNode(TreeNode* node, string key) {
    if (node == nullptr) {
        return node;
    }
    
    operCount++;
    if (key < node->key) {
        node->left = deleteNode(node->left, key);
    } else if (key > node->key) {
        node->right = deleteNode(node->right, key);
    } else {
        // Нашли узел для удаления
        if (node->left == nullptr || node->right == nullptr) {
            TreeNode* temp = node->left ? node->left : node->right;
            
            if (temp == nullptr) {
                temp = node;
                node = nullptr;
            } else {
                *node = *temp;
            }
            
            delete temp;
        } else {
            // У узла два потомка
            TreeNode* temp = findMin(node->right);
            node->key = temp->key;
            node->polinom = temp->polinom;
            node->right = deleteNode(node->right, temp->key);
        }
    }
    
    if (node == nullptr) {
        return node;
    }
    
    // Обновляем высоту
    node->height = 1 + max(getHeight(node->left), getHeight(node->right));
    
    // Балансируем дерево
    int balance = getBalance(node);
    
    
    if (balance > 1 && getBalance(node->left) >= 0) {
        return rotateRight(node);
    }
    
    
    if (balance > 1 && getBalance(node->left) < 0) {
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }
    
    
    if (balance < -1 && getBalance(node->right) <= 0) {
        return rotateLeft(node);
    }
    
    
    if (balance < -1 && getBalance(node->right) > 0) {
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }
    
    return node;
}

void AVLTable::insert(string key, Polinom pol) {
    operCount = 0;
    root = insertNode(root, key, pol);
}

bool AVLTable::find(string key, Polinom& result) {
    operCount = 0;
    TreeNode* current = root;
    
    while (current != nullptr) {
        operCount++;
        
        if (key == current->key) {
            result = current->polinom;
            return true;
        }
        
        if (key < current->key) {
            current = current->left;
        } else {
            current = current->right;
        }
    }
    
    return false;
}

bool AVLTable::remove(string key) {
    operCount = 0;
    
    // Проверяем есть ли такой ключ
    TreeNode* temp = root;
    bool exists = false;
    
    while (temp != nullptr) {
        if (key == temp->key) {
            exists = true;
            break;
        }
        if (key < temp->key) {
            temp = temp->left;
        } else {
            temp = temp->right;
        }
    }
    
    if (exists == false) {
        return false;
    }
    
    root = deleteNode(root, key);
    return true;
}
