#ifndef MYSTL_SPLAY_TREE_HPP
#define MYSTL_SPLAY_TREE_HPP

#include <cstddef>
#include <functional>
#include "vector.hpp"

namespace mystl {

// 伸展树：每次访问把目标结点旋转到根，利用局部性获得摊还效率。
template <class T, class Compare = std::less<T> >
class SplayTree {
private:
    struct Node {
        T value;
        Node* left;
        Node* right;
        Node* parent;
        explicit Node(const T& v) : value(v), left(0), right(0), parent(0) {}
    };

public:
    SplayTree() : root_(0), size_(0), compare_() {}
    SplayTree(const SplayTree&) = delete;
    SplayTree& operator=(const SplayTree&) = delete;
    ~SplayTree() { clear(); }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear() { clear_impl(root_); root_ = 0; size_ = 0; }

    bool insert(const T& value) {
        if (!root_) {
            root_ = new Node(value);
            size_ = 1;
            return true;
        }
        Node* cur = root_;
        while (true) {
            if (compare_(value, cur->value)) {
                if (cur->left) {
                    cur = cur->left;
                } else {
                    cur->left = new Node(value);
                    cur->left->parent = cur;
                    splay(cur->left);
                    ++size_;
                    return true;
                }
            } else if (compare_(cur->value, value)) {
                if (cur->right) {
                    cur = cur->right;
                } else {
                    cur->right = new Node(value);
                    cur->right->parent = cur;
                    splay(cur->right);
                    ++size_;
                    return true;
                }
            } else {
                splay(cur);
                return false;
            }
        }
    }

    bool contains(const T& value) {
        Node* cur = root_;
        Node* last = 0;
        while (cur) {
            last = cur;
            if (compare_(value, cur->value)) {
                cur = cur->left;
            } else if (compare_(cur->value, value)) {
                cur = cur->right;
            } else {
                splay(cur);
                return true;
            }
        }
        if (last) {
            splay(last);
        }
        return false;
    }

    bool erase(const T& value) {
        Node* target = find_node(value);
        if (!target) {
            return false;
        }
        splay(target);
        Node* left = root_->left;
        Node* right = root_->right;
        if (left) {
            left->parent = 0;
        }
        if (right) {
            right->parent = 0;
        }
        delete root_;
        root_ = left;
        --size_;
        if (root_) {
            Node* maximum = root_;
            while (maximum->right) {
                maximum = maximum->right;
            }
            splay(maximum);
            root_->right = right;
            if (right) {
                right->parent = root_;
            }
        } else {
            root_ = right;
        }
        return true;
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
    void rotate(Node* x) {
        Node* p = x->parent;
        Node* g = p ? p->parent : 0;
        if (!p) {
            return;
        }
        if (p->left == x) {
            p->left = x->right;
            if (x->right) {
                x->right->parent = p;
            }
            x->right = p;
        } else {
            p->right = x->left;
            if (x->left) {
                x->left->parent = p;
            }
            x->left = p;
        }
        p->parent = x;
        x->parent = g;
        if (g) {
            if (g->left == p) {
                g->left = x;
            } else {
                g->right = x;
            }
        }
    }

    void splay(Node* x) {
        if (!x) {
            return;
        }
        while (x->parent) {
            Node* p = x->parent;
            Node* g = p->parent;
            if (!g) {
                rotate(x);
            } else if ((g->left == p) == (p->left == x)) {
                rotate(p);
                rotate(x);
            } else {
                rotate(x);
                rotate(x);
            }
        }
        root_ = x;
    }

    Node* find_node(const T& value) const {
        Node* cur = root_;
        while (cur) {
            if (compare_(value, cur->value)) {
                cur = cur->left;
            } else if (compare_(cur->value, value)) {
                cur = cur->right;
            } else {
                return cur;
            }
        }
        return 0;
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
