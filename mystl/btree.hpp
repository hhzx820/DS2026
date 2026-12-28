#ifndef MYSTL_BTREE_HPP
#define MYSTL_BTREE_HPP

#include <cstddef>
#include <functional>
#include "vector.hpp"

namespace mystl {

// B 树：所有叶结点同层，每个非根结点至少 MinDegree-1 个键。
// 这里实现标准的插入、删除、查找与中序遍历；MinDegree 默认 3。
template <class T, std::size_t MinDegree = 3, class Compare = std::less<T> >
class BTree {
private:
    struct Node {
        bool leaf;
        vector<T> keys;
        vector<Node*> children;
        explicit Node(bool is_leaf) : leaf(is_leaf) {}
    };

public:
    BTree() : root_(0), size_(0), compare_() {}
    BTree(const BTree&) = delete;
    BTree& operator=(const BTree&) = delete;

    ~BTree() { clear(); }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t min_degree() const { return MinDegree; }

    void clear() {
        clear_impl(root_);
        root_ = 0;
        size_ = 0;
    }

    bool contains(const T& value) const {
        return search(root_, value);
    }

    bool insert(const T& value) {
        if (!root_) {
            root_ = new Node(true);
        }
        if (root_->keys.size() == 2 * MinDegree - 1) {
            Node* new_root = new Node(false);
            new_root->children.push_back(root_);
            split_child(new_root, 0);
            root_ = new_root;
        }
        if (insert_nonfull(root_, value)) {
            ++size_;
            return true;
        }
        return false;
    }

    bool erase(const T& value) {
        if (!root_) {
            return false;
        }
        bool removed = false;
        remove(root_, value, removed);
        if (removed) {
            --size_;
            if (root_->keys.empty()) {
                if (root_->leaf) {
                    delete root_;
                    root_ = 0;
                } else {
                    Node* old = root_;
                    root_ = root_->children[0];
                    delete old;
                }
            }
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
        if (!root_) {
            return size_ == 0;
        }
        if (root_->keys.size() > 2 * MinDegree - 1) {
            return false;
        }
        if (!root_->leaf && root_->keys.empty()) {
            return false;
        }
        T previous;
        bool has_previous = false;
        return validate_impl(root_, true, previous, has_previous);
    }

private:
    void clear_impl(Node* node) {
        if (!node) {
            return;
        }
        for (std::size_t i = 0; i < node->children.size(); ++i) {
            clear_impl(node->children[i]);
        }
        delete node;
    }

    bool search(Node* node, const T& value) const {
        if (!node) {
            return false;
        }
        std::size_t pos = 0;
        while (pos < node->keys.size() && compare_(node->keys[pos], value)) {
            ++pos;
        }
        if (pos < node->keys.size() &&
            !compare_(value, node->keys[pos]) &&
            !compare_(node->keys[pos], value)) {
            return true;
        }
        if (node->leaf) {
            return false;
        }
        return search(node->children[pos], value);
    }

    void split_child(Node* parent, std::size_t index) {
        Node* child = parent->children[index];
        Node* right = new Node(child->leaf);
        T middle = child->keys[MinDegree - 1];

        for (std::size_t i = MinDegree; i < child->keys.size(); ++i) {
            right->keys.push_back(child->keys[i]);
        }
        if (!child->leaf) {
            for (std::size_t i = MinDegree; i < child->children.size(); ++i) {
                right->children.push_back(child->children[i]);
            }
            child->children.resize(MinDegree);
        }
        child->keys.resize(MinDegree - 1);

        parent->keys.insert(parent->keys.begin() + index, middle);
        parent->children.insert(parent->children.begin() + index + 1, right);
    }

    bool insert_nonfull(Node* node, const T& value) {
        std::size_t pos = 0;
        while (pos < node->keys.size() && compare_(node->keys[pos], value)) {
            ++pos;
        }
        if (pos < node->keys.size() &&
            !compare_(value, node->keys[pos]) &&
            !compare_(node->keys[pos], value)) {
            return false;
        }
        if (node->leaf) {
            node->keys.insert(node->keys.begin() + pos, value);
            return true;
        }
        if (node->children[pos]->keys.size() == 2 * MinDegree - 1) {
            split_child(node, pos);
            if (compare_(node->keys[pos], value)) {
                ++pos;
            }
        }
        return insert_nonfull(node->children[pos], value);
    }

    static T maximum_key(Node* node) {
        while (!node->leaf) {
            node = node->children[node->children.size() - 1];
        }
        return node->keys[node->keys.size() - 1];
    }

    static T minimum_key(Node* node) {
        while (!node->leaf) {
            node = node->children[0];
        }
        return node->keys[0];
    }

    void borrow_from_previous(Node* parent, std::size_t index) {
        Node* child = parent->children[index];
        Node* sibling = parent->children[index - 1];
        child->keys.insert(child->keys.begin(), parent->keys[index - 1]);
        parent->keys[index - 1] = sibling->keys.back();
        sibling->keys.pop_back();
        if (!child->leaf) {
            child->children.insert(child->children.begin(), sibling->children.back());
            sibling->children.pop_back();
        }
    }

    void borrow_from_next(Node* parent, std::size_t index) {
        Node* child = parent->children[index];
        Node* sibling = parent->children[index + 1];
        child->keys.push_back(parent->keys[index]);
        parent->keys[index] = sibling->keys[0];
        sibling->keys.erase(sibling->keys.begin());
        if (!child->leaf) {
            child->children.push_back(sibling->children[0]);
            sibling->children.erase(sibling->children.begin());
        }
    }

    void merge(Node* parent, std::size_t index) {
        Node* left = parent->children[index];
        Node* right = parent->children[index + 1];
        left->keys.push_back(parent->keys[index]);
        for (std::size_t i = 0; i < right->keys.size(); ++i) {
            left->keys.push_back(right->keys[i]);
        }
        if (!left->leaf) {
            for (std::size_t i = 0; i < right->children.size(); ++i) {
                left->children.push_back(right->children[i]);
            }
        }
        parent->keys.erase(parent->keys.begin() + index);
        parent->children.erase(parent->children.begin() + index + 1);
        delete right;
    }

    void fill(Node* node, std::size_t index) {
        if (index > 0 && node->children[index - 1]->keys.size() >= MinDegree) {
            borrow_from_previous(node, index);
        } else if (index + 1 < node->children.size() &&
                   node->children[index + 1]->keys.size() >= MinDegree) {
            borrow_from_next(node, index);
        } else {
            if (index == node->children.size() - 1) {
                --index;
            }
            merge(node, index);
        }
    }

    void remove(Node* node, const T& value, bool& removed) {
        if (!node) {
            return;
        }
        std::size_t pos = 0;
        while (pos < node->keys.size() && compare_(node->keys[pos], value)) {
            ++pos;
        }
        if (pos < node->keys.size() &&
            !compare_(value, node->keys[pos]) &&
            !compare_(node->keys[pos], value)) {
            removed = true;
            if (node->leaf) {
                node->keys.erase(node->keys.begin() + pos);
                return;
            }
            Node* left = node->children[pos];
            Node* right = node->children[pos + 1];
            if (left->keys.size() >= MinDegree) {
                T previous = maximum_key(left);
                node->keys[pos] = previous;
                bool ignored = false;
                remove(left, previous, ignored);
            } else if (right->keys.size() >= MinDegree) {
                T next = minimum_key(right);
                node->keys[pos] = next;
                bool ignored = false;
                remove(right, next, ignored);
            } else {
                merge(node, pos);
                bool ignored = false;
                remove(left, value, ignored);
            }
            return;
        }
        if (node->leaf) {
            return;
        }
        bool last_child = (pos == node->keys.size());
        if (last_child) {
            if (node->children[pos]->keys.size() == MinDegree - 1) {
                if (node->children[pos - 1]->keys.size() >= MinDegree) {
                    borrow_from_previous(node, pos);
                } else {
                    merge(node, pos - 1);
                    --pos;
                }
            }
            remove(node->children[pos], value, removed);
        } else {
            if (node->children[pos]->keys.size() == MinDegree - 1) {
                fill(node, pos);
            }
            remove(node->children[pos], value, removed);
        }
    }

    template <class Visitor>
    void inorder_impl(Node* node, Visitor& visitor) const {
        if (!node) {
            return;
        }
        for (std::size_t i = 0; i < node->keys.size(); ++i) {
            if (!node->leaf) {
                inorder_impl(node->children[i], visitor);
            }
            visitor(node->keys[i]);
        }
        if (!node->leaf) {
            inorder_impl(node->children[node->keys.size()], visitor);
        }
    }

    void inorder_collect(Node* node, vector<T>& out) const {
        if (!node) {
            return;
        }
        for (std::size_t i = 0; i < node->keys.size(); ++i) {
            if (!node->leaf) {
                inorder_collect(node->children[i], out);
            }
            out.push_back(node->keys[i]);
        }
        if (!node->leaf) {
            inorder_collect(node->children[node->keys.size()], out);
        }
    }

    bool validate_impl(Node* node, bool is_root, T& previous, bool& has_previous) const {
        if (node->keys.size() > 2 * MinDegree - 1) {
            return false;
        }
        if (!is_root && node->keys.size() < MinDegree - 1) {
            return false;
        }
        for (std::size_t i = 0; i < node->keys.size(); ++i) {
            if (!node->leaf && !validate_impl(node->children[i], false, previous, has_previous)) {
                return false;
            }
            if (has_previous && !compare_(previous, node->keys[i])) {
                return false;
            }
            previous = node->keys[i];
            has_previous = true;
        }
        if (!node->leaf) {
            if (!validate_impl(node->children[node->keys.size()], false, previous, has_previous)) {
                return false;
            }
        }
        return true;
    }

    Node* root_;
    std::size_t size_;
    Compare compare_;
};

} // namespace mystl

#endif
