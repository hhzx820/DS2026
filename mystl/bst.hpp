#ifndef MYSTL_BST_HPP
#define MYSTL_BST_HPP

#include <cstddef>
#include <functional>
#include "vector.hpp"

namespace mystl {

// 二叉搜索树：左子树键更小，右子树键更大；重复键忽略。
template <class T, class Compare = std::less<T> >
class BST {
private:
    struct Node {
        T value;
        Node* left;
        Node* right;
        explicit Node(const T& v) : value(v), left(0), right(0) {}
    };

public:
    BST() : root_(0), size_(0), compare_() {}
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;
    ~BST() { clear(); }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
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

    std::size_t height() const { return height_impl(root_); }

    const T& minimum() const { return minimum_node(root_)->value; }
    const T& maximum() const { return maximum_node(root_)->value; }

    bool validate() const {
        T previous;
        bool has_previous = false;
        return validate_impl(root_, previous, has_previous);
    }

private:
    static void clear_impl(Node* node) {
        if (!node) {
            return;
        }
        clear_impl(node->left);
        clear_impl(node->right);
        delete node;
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
        }
        return node;
    }

    static Node* minimum_node(Node* node) {
        while (node && node->left) {
            node = node->left;
        }
        return node;
    }

    static Node* maximum_node(Node* node) {
        while (node && node->right) {
            node = node->right;
        }
        return node;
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
            if (!node->left) {
                Node* right = node->right;
                delete node;
                return right;
            }
            if (!node->right) {
                Node* left = node->left;
                delete node;
                return left;
            }
            Node* successor = minimum_node(node->right);
            node->value = successor->value;
            bool removed_min = false;
            node->right = erase_impl(node->right, successor->value, removed_min);
        }
        return node;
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

    static std::size_t height_impl(Node* node) {
        if (!node) {
            return 0;
        }
        std::size_t a = height_impl(node->left);
        std::size_t b = height_impl(node->right);
        return 1 + (a > b ? a : b);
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
