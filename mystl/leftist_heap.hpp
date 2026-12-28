#ifndef MYSTL_LEFTIST_HEAP_HPP
#define MYSTL_LEFTIST_HEAP_HPP

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include "queue.hpp"

namespace mystl {

// 左式堆：合并操作为 O(log n)，用 null path length 保持左倾。
template <class T, class Compare = std::greater<T> >
class LeftistHeap {
private:
    struct Node {
        T value;
        std::size_t npl;
        Node* left;
        Node* right;
        explicit Node(const T& v) : value(v), npl(1), left(0), right(0) {}
    };

public:
    LeftistHeap() : root_(0), size_(0), compare_() {}
    explicit LeftistHeap(const Compare& compare) : root_(0), size_(0), compare_(compare) {}

    LeftistHeap(const LeftistHeap&) = delete;
    LeftistHeap& operator=(const LeftistHeap&) = delete;

    ~LeftistHeap() { clear(); }

    bool empty() const { return root_ == 0; }
    std::size_t size() const { return size_; }

    const T& top() const {
        if (!root_) {
            throw std::out_of_range("mystl::LeftistHeap::top");
        }
        return root_->value;
    }

    void push(const T& value) {
        root_ = meld(root_, new Node(value));
        ++size_;
    }

    void pop() {
        if (!root_) {
            return;
        }
        Node* old = root_;
        root_ = meld(root_->left, root_->right);
        delete old;
        --size_;
    }

    void clear() {
        // 用自编队列做非递归释放，避免深树递归栈过大。
        if (!root_) {
            size_ = 0;
            return;
        }
        queue<Node*> q;
        q.push(root_);
        while (!q.empty()) {
            Node* node = q.front();
            q.pop();
            if (node->left) {
                q.push(node->left);
            }
            if (node->right) {
                q.push(node->right);
            }
            delete node;
        }
        root_ = 0;
        size_ = 0;
    }

private:
    static std::size_t npl(Node* node) {
        return node ? node->npl : 0;
    }

    Node* meld(Node* a, Node* b) {
        if (!a) {
            return b;
        }
        if (!b) {
            return a;
        }
        if (compare_(a->value, b->value)) {
            std::swap(a, b);
        }
        a->right = meld(a->right, b);
        if (npl(a->left) < npl(a->right)) {
            std::swap(a->left, a->right);
        }
        a->npl = npl(a->right) + 1;
        return a;
    }

    Node* root_;
    std::size_t size_;
    Compare compare_;
};

} // namespace mystl

#endif
