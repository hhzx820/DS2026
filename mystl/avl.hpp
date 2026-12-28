#ifndef MYSTL_AVL_HPP
#define MYSTL_AVL_HPP

#include <cstddef>
#include <functional>
#include "vector.hpp"

namespace mystl {

// AVL 树：任意结点左右子树高度差不超过 1，插入删除后通过旋转恢复平衡。
template <class T, class Compare = std::less<T> >
class AVLTree {
private:
    struct Node {
        T value;
        int height;
        Node* left;
        Node* right;
        explicit Node(const T& v) : value(v), height(1), left(0), right(0) {}
    };

public:
    AVLTree() : root_(0), size_(0), compare_() {}
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree() { clear(); }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t height() const { return height(root_); }
    void clear() { clear_impl(root_); root_ = 0; size_ = 0; }

    bool insert(const T& value) {
        bool inserted = false;
        root_ = insert_impl(root_, value, inserted);
        if (inserted) {
            ++size_;
        }
        return inserted;
    }

    bool contains(const T& value) const {
        Node* cur = root_;
        while (cur) {
            if (compare_(value, cur->value)) {
                cur = cur->left;
            } else if (compare_(cur->value, value)) {
                cur = cur->right;
            } else {
                return true;
            }
        }
        return false;
    }

    bool erase(const T& value) {
        bool removed = false;
        root_ = erase_impl(root_, value, removed);
        if (removed) {
            --size_;
        }
        return removed;
    }

    template <class Visitor>
    void inorder(Visitor visitor) const {
        inorder_impl(root_, visitor);
    }

    void collect(vector<T>& out) const {
        inorder_collect(root_, out);
    }

    bool validate() const {
        T previous;
        bool has_previous = false;
        return validate_impl(root_, previous, has_previous);
    }

private:
    static int height(Node* node) { return node ? node->height : 0; }

    static void update_height(Node* node) {
        if (!node) {
            return;
        }
        int lh = height(node->left);
        int rh = height(node->right);
        node->height = 1 + (lh > rh ? lh : rh);
    }

    static int balance_factor(Node* node) {
        return node ? height(node->left) - height(node->right) : 0;
    }

    static Node* rotate_right(Node* y) {
        Node* x = y->left;
        Node* middle = x->right;
        x->right = y;
        y->left = middle;
        update_height(y);
        update_height(x);
        return x;
    }

    static Node* rotate_left(Node* x) {
        Node* y = x->right;
        Node* middle = y->left;
        y->left = x;
        x->right = middle;
        update_height(x);
        update_height(y);
        return y;
    }

    static Node* rebalance(Node* node) {
        if (!node) {
            return 0;
        }
        update_height(node);
        int bf = balance_factor(node);
        if (bf > 1) {
            if (balance_factor(node->left) < 0) {
                node->left = rotate_left(node->left);
            }
            return rotate_right(node);
        }
        if (bf < -1) {
            if (balance_factor(node->right) > 0) {
                node->right = rotate_right(node->right);
            }
            return rotate_left(node);
        }
        return node;
    }

    Node* insert_impl(Node* node, const T& value, bool& inserted) {
        if (!node) {
            inserted = true;
            return new Node(value);
        }
        if (compare_(value, node->value)) {
            node->left = insert_impl(node->left, value, inserted);
        } else if (compare_(node->value, value)) {
            node->right = insert_impl(node->right, value, inserted);
        } else {
            return node;
        }
        return rebalance(node);
    }

    static Node* extract_min(Node* node, Node*& minimum) {
        if (!node->left) {
            minimum = node;
            return node->right;
        }
        node->left = extract_min(node->left, minimum);
        return rebalance(node);
    }

    Node* erase_impl(Node* node, const T& value, bool& removed) {
        if (!node) {
            return 0;
        }
        if (compare_(value, node->value)) {
            node->left = erase_impl(node->left, value, removed);
        } else if (compare_(node->value, value)) {
            node->right = erase_impl(node->right, value, removed);
        } else {
            removed = true;
            Node* left = node->left;
            Node* right = node->right;
            if (!left || !right) {
                delete node;
                return left ? left : right;
            }
            Node* successor = 0;
            right = extract_min(right, successor);
            successor->left = left;
            successor->right = right;
            delete node;
            return rebalance(successor);
        }
        return rebalance(node);
    }

    static void clear_impl(Node* node) {
        if (!node) {
            return;
        }
        clear_impl(node->left);
        clear_impl(node->right);
        delete node;
    }

    template <class Visitor>
    static void inorder_impl(Node* node, Visitor& visitor) {
        if (!node) {
            return;
        }
        inorder_impl(node->left, visitor);
        visitor(node->value);
        inorder_impl(node->right, visitor);
    }

    static void inorder_collect(Node* node, vector<T>& out) {
        if (!node) {
            return;
        }
        inorder_collect(node->left, out);
        out.push_back(node->value);
        inorder_collect(node->right, out);
    }

    bool validate_impl(Node* node, T& previous, bool& has_previous) const {
        if (!node) {
            return true;
        }
        if (!validate_impl(node->left, previous, has_previous)) {
            return false;
        }
        if (has_previous && !compare_(previous, node->value)) {
            return false;
        }
        int diff = height(node->left) - height(node->right);
        if (diff < -1 || diff > 1) {
            return false;
        }
        previous = node->value;
        has_previous = true;
        return validate_impl(node->right, previous, has_previous);
    }

    Node* root_;
    std::size_t size_;
    Compare compare_;
};

} // namespace mystl

#endif
