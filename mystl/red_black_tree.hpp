#ifndef MYSTL_RED_BLACK_TREE_HPP
#define MYSTL_RED_BLACK_TREE_HPP

#include <cstddef>
#include <functional>
#include "vector.hpp"

namespace mystl {

// 红黑树：用颜色约束近似平衡，插入删除均在 O(log n) 内完成。
template <class T, class Compare = std::less<T> >
class RedBlackTree {
private:
    enum Color { RED, BLACK };

    struct Node {
        T value;
        Color color;
        Node* left;
        Node* right;
        Node* parent;
        explicit Node(const T& v) : value(v), color(RED), left(0), right(0), parent(0) {}
    };

public:
    RedBlackTree() : nil_(new Node(T())), root_(nil_), size_(0), compare_() {
        nil_->color = BLACK;
        nil_->left = nil_->right = nil_->parent = nil_;
        root_ = nil_;
    }

    RedBlackTree(const RedBlackTree&) = delete;
    RedBlackTree& operator=(const RedBlackTree&) = delete;

    ~RedBlackTree() {
        clear_impl(root_);
        delete nil_;
    }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }

    void clear() {
        clear_impl(root_);
        root_ = nil_;
        nil_->parent = nil_;
        size_ = 0;
    }

    bool insert(const T& value) {
        Node* y = nil_;
        Node* x = root_;
        while (x != nil_) {
            y = x;
            if (compare_(value, x->value)) {
                x = x->left;
            } else if (compare_(x->value, value)) {
                x = x->right;
            } else {
                return false;
            }
        }
        Node* z = new Node(value);
        z->left = z->right = z->parent = nil_;
        z->parent = y;
        if (y == nil_) {
            root_ = z;
        } else if (compare_(value, y->value)) {
            y->left = z;
        } else {
            y->right = z;
        }
        insert_fixup(z);
        ++size_;
        return true;
    }

    bool contains(const T& value) const {
        Node* cur = root_;
        while (cur != nil_) {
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
        Node* z = find_node(value);
        if (z == nil_) {
            return false;
        }
        Node* y = z;
        Node* x = nil_;
        Color y_original_color = y->color;
        if (z->left == nil_) {
            x = z->right;
            transplant(z, z->right);
        } else if (z->right == nil_) {
            x = z->left;
            transplant(z, z->left);
        } else {
            y = minimum_node(z->right);
            y_original_color = y->color;
            x = y->right;
            if (y->parent == z) {
                x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }
        delete z;
        if (y_original_color == BLACK) {
            delete_fixup(x);
        }
        --size_;
        return true;
    }

    template <class Visitor>
    void inorder(Visitor visitor) const {
        inorder_impl(root_, visitor);
    }

    void collect(vector<T>& out) const {
        inorder_collect(root_, out);
    }

    std::size_t height() const { return height_impl(root_); }

    bool validate() const {
        if (root_ == nil_) {
            return size_ == 0;
        }
        if (root_->color != BLACK) {
            return false;
        }
        T previous;
        bool has_previous = false;
        int black_height = 0;
        return validate_impl(root_, previous, has_previous, black_height);
    }

private:
    Node* find_node(const T& value) const {
        Node* cur = root_;
        while (cur != nil_) {
            if (compare_(value, cur->value)) {
                cur = cur->left;
            } else if (compare_(cur->value, value)) {
                cur = cur->right;
            } else {
                return cur;
            }
        }
        return nil_;
    }

    Node* minimum_node(Node* node) const {
        while (node->left != nil_) {
            node = node->left;
        }
        return node;
    }

    void rotate_left(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if (y->left != nil_) {
            y->left->parent = x;
        }
        y->parent = x->parent;
        if (x->parent == nil_) {
            root_ = y;
        } else if (x == x->parent->left) {
            x->parent->left = y;
        } else {
            x->parent->right = y;
        }
        y->left = x;
        x->parent = y;
    }

    void rotate_right(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        if (x->right != nil_) {
            x->right->parent = y;
        }
        x->parent = y->parent;
        if (y->parent == nil_) {
            root_ = x;
        } else if (y == y->parent->right) {
            y->parent->right = x;
        } else {
            y->parent->left = x;
        }
        x->right = y;
        y->parent = x;
    }

    void insert_fixup(Node* z) {
        while (z->parent->color == RED) {
            if (z->parent == z->parent->parent->left) {
                Node* uncle = z->parent->parent->right;
                if (uncle->color == RED) {
                    z->parent->color = BLACK;
                    uncle->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        rotate_left(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotate_right(z->parent->parent);
                }
            } else {
                Node* uncle = z->parent->parent->left;
                if (uncle->color == RED) {
                    z->parent->color = BLACK;
                    uncle->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        rotate_right(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotate_left(z->parent->parent);
                }
            }
        }
        root_->color = BLACK;
    }

    void transplant(Node* u, Node* v) {
        if (u->parent == nil_) {
            root_ = v;
        } else if (u == u->parent->left) {
            u->parent->left = v;
        } else {
            u->parent->right = v;
        }
        v->parent = u->parent;
    }

    void delete_fixup(Node* x) {
        while (x != root_ && x->color == BLACK) {
            if (x == x->parent->left) {
                Node* w = x->parent->right;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotate_left(x->parent);
                    w = x->parent->right;
                }
                if (w->left->color == BLACK && w->right->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->right->color == BLACK) {
                        w->left->color = BLACK;
                        w->color = RED;
                        rotate_right(w);
                        w = x->parent->right;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->right->color = BLACK;
                    rotate_left(x->parent);
                    x = root_;
                }
            } else {
                Node* w = x->parent->left;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotate_right(x->parent);
                    w = x->parent->left;
                }
                if (w->right->color == BLACK && w->left->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->left->color == BLACK) {
                        w->right->color = BLACK;
                        w->color = RED;
                        rotate_left(w);
                        w = x->parent->left;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->left->color = BLACK;
                    rotate_right(x->parent);
                    x = root_;
                }
            }
        }
        x->color = BLACK;
    }

    void clear_impl(Node* node) {
        if (!node || node == nil_) {
            return;
        }
        clear_impl(node->left);
        clear_impl(node->right);
        delete node;
    }

    template <class Visitor>
    void inorder_impl(Node* node, Visitor& visitor) const {
        if (node == nil_) {
            return;
        }
        inorder_impl(node->left, visitor);
        visitor(node->value);
        inorder_impl(node->right, visitor);
    }

    void inorder_collect(Node* node, vector<T>& out) const {
        if (node == nil_) {
            return;
        }
        inorder_collect(node->left, out);
        out.push_back(node->value);
        inorder_collect(node->right, out);
    }

    std::size_t height_impl(Node* node) const {
        if (node == nil_) {
            return 0;
        }
        std::size_t a = height_impl(node->left);
        std::size_t b = height_impl(node->right);
        return 1 + (a > b ? a : b);
    }

    bool validate_impl(Node* node, T& previous, bool& has_previous, int& black_height) const {
        if (node == nil_) {
            black_height = 1;
            return true;
        }
        if (node->color == RED &&
            (node->left->color == RED || node->right->color == RED)) {
            return false;
        }
        int left_height = 0;
        int right_height = 0;
        if (!validate_impl(node->left, previous, has_previous, left_height)) {
            return false;
        }
        if (has_previous && !compare_(previous, node->value)) {
            return false;
        }
        previous = node->value;
        has_previous = true;
        if (!validate_impl(node->right, previous, has_previous, right_height)) {
            return false;
        }
        if (left_height != right_height) {
            return false;
        }
        black_height = left_height + (node->color == BLACK ? 1 : 0);
        return true;
    }

    Node* nil_;
    Node* root_;
    std::size_t size_;
    Compare compare_;
};

} // namespace mystl

#endif
