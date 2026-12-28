#ifndef MYSTL_LIST_HPP
#define MYSTL_LIST_HPP

#include <cstddef>

namespace mystl {

// 双向链表，提供双向迭代器和首尾插入删除，用于散列表拉链等结构。
template <class T>
class list {
private:
    struct Node {
        T value;
        Node* prev;
        Node* next;
        explicit Node(const T& v) : value(v), prev(0), next(0) {}
    };

public:
    class iterator {
    public:
        typedef T value_type;
        iterator() : node_(0) {}
        explicit iterator(Node* node) : node_(node) {}

        T& operator*() { return node_->value; }
        const T& operator*() const { return node_->value; }
        T* operator->() { return &node_->value; }
        const T* operator->() const { return &node_->value; }

        iterator& operator++() {
            node_ = node_->next;
            return *this;
        }
        iterator operator++(int) {
            iterator old(*this);
            node_ = node_->next;
            return old;
        }
        iterator& operator--() {
            node_ = node_->prev;
            return *this;
        }
        iterator operator--(int) {
            iterator old(*this);
            node_ = node_->prev;
            return old;
        }
        bool operator==(const iterator& other) const { return node_ == other.node_; }
        bool operator!=(const iterator& other) const { return node_ != other.node_; }

    private:
        Node* node_;
        friend class list;
    };

    class const_iterator {
    public:
        typedef const T value_type;
        const_iterator() : node_(0) {}
        explicit const_iterator(const Node* node) : node_(node) {}

        const T& operator*() const { return node_->value; }
        const T* operator->() const { return &node_->value; }

        const_iterator& operator++() {
            node_ = node_->next;
            return *this;
        }
        const_iterator operator++(int) {
            const_iterator old(*this);
            node_ = node_->next;
            return old;
        }
        bool operator==(const const_iterator& other) const { return node_ == other.node_; }
        bool operator!=(const const_iterator& other) const { return node_ != other.node_; }

    private:
        const Node* node_;
    };

    list() : head_(0), tail_(0), size_(0) {}

    list(const list& other) : head_(0), tail_(0), size_(0) {
        for (const_iterator it = other.begin(); it != other.end(); ++it) {
            push_back(*it);
        }
    }

    list& operator=(const list& other) {
        if (this != &other) {
            clear();
            for (const_iterator it = other.begin(); it != other.end(); ++it) {
                push_back(*it);
            }
        }
        return *this;
    }

    ~list() {
        clear();
    }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }

    T& front() { return head_->value; }
    const T& front() const { return head_->value; }
    T& back() { return tail_->value; }
    const T& back() const { return tail_->value; }

    iterator begin() { return iterator(head_); }
    iterator end() { return iterator(0); }
    const_iterator begin() const { return const_iterator(head_); }
    const_iterator end() const { return const_iterator(0); }

    void clear() {
        Node* current = head_;
        while (current) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        head_ = tail_ = 0;
        size_ = 0;
    }

    void push_front(const T& value) {
        Node* node = new Node(value);
        node->next = head_;
        if (head_) {
            head_->prev = node;
        } else {
            tail_ = node;
        }
        head_ = node;
        ++size_;
    }

    void push_back(const T& value) {
        Node* node = new Node(value);
        node->prev = tail_;
        if (tail_) {
            tail_->next = node;
        } else {
            head_ = node;
        }
        tail_ = node;
        ++size_;
    }

    void pop_front() {
        if (!head_) {
            return;
        }
        Node* old = head_;
        head_ = head_->next;
        if (head_) {
            head_->prev = 0;
        } else {
            tail_ = 0;
        }
        delete old;
        --size_;
    }

    void pop_back() {
        if (!tail_) {
            return;
        }
        Node* old = tail_;
        tail_ = tail_->prev;
        if (tail_) {
            tail_->next = 0;
        } else {
            head_ = 0;
        }
        delete old;
        --size_;
    }

    iterator insert(iterator position, const T& value) {
        if (position == end()) {
            push_back(value);
            return iterator(tail_);
        }
        Node* next = position.node_;
        Node* node = new Node(value);
        node->next = next;
        node->prev = next->prev;
        if (next->prev) {
            next->prev->next = node;
        } else {
            head_ = node;
        }
        next->prev = node;
        ++size_;
        return iterator(node);
    }

    iterator erase(iterator position) {
        Node* node = position.node_;
        if (!node) {
            return end();
        }
        if (node->prev) {
            node->prev->next = node->next;
        } else {
            head_ = node->next;
        }
        if (node->next) {
            node->next->prev = node->prev;
        } else {
            tail_ = node->prev;
        }
        Node* next = node->next;
        delete node;
        --size_;
        return iterator(next);
    }

private:
    Node* head_;
    Node* tail_;
    std::size_t size_;
};

} // namespace mystl

#endif
