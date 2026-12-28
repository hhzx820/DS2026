#ifndef MYSTL_SKIP_LIST_HPP
#define MYSTL_SKIP_LIST_HPP

#include <cstddef>
#include <functional>
#include "vector.hpp"

namespace mystl {

// 跳表：按概率提升层数，查找/插入/删除期望 O(log n)。
template <class Key, class Value, class Compare = std::less<Key> >
class SkipList {
private:
    struct Node {
        Key key;
        Value value;
        vector<Node*> forward;
        Node(int level) : key(), value(), forward(level + 1, 0) {}
        Node(const Key& k, const Value& v, int level)
            : key(k), value(v), forward(level + 1, 0) {}
    };

public:
    explicit SkipList(std::size_t max_level = 16)
        : head_(new Node(static_cast<int>(max_level))),
          max_level_(max_level), level_(0), size_(0), compare_(),
          random_state_(0x9e3779b9u) {}

    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    ~SkipList() {
        clear();
        delete head_;
    }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t level() const { return level_; }

    void clear() {
        Node* cur = head_->forward[0];
        while (cur) {
            Node* next = cur->forward[0];
            delete cur;
            cur = next;
        }
        for (std::size_t i = 0; i < head_->forward.size(); ++i) {
            head_->forward[i] = 0;
        }
        level_ = 0;
        size_ = 0;
    }

    bool insert(const Key& key, const Value& value) {
        vector<Node*> update(max_level_ + 1, 0);
        Node* cur = head_;
        for (std::size_t i = level_ + 1; i > 0; --i) {
            std::size_t level = i - 1;
            while (cur->forward[level] &&
                   compare_(cur->forward[level]->key, key)) {
                cur = cur->forward[level];
            }
            update[level] = cur;
        }
        cur = cur->forward[0];
        if (cur && !compare_(key, cur->key) && !compare_(cur->key, key)) {
            cur->value = value;
            return false;
        }
        std::size_t new_level = random_level();
        if (new_level > level_) {
            for (std::size_t i = level_ + 1; i <= new_level; ++i) {
                update[i] = head_;
            }
            level_ = new_level;
        }
        Node* node = new Node(key, value, static_cast<int>(new_level));
        for (std::size_t i = 0; i <= new_level; ++i) {
            node->forward[i] = update[i]->forward[i];
            update[i]->forward[i] = node;
        }
        ++size_;
        return true;
    }

    bool get(const Key& key, Value& result) const {
        Node* cur = head_;
        for (std::size_t i = level_ + 1; i > 0; --i) {
            std::size_t level = i - 1;
            while (cur->forward[level] &&
                   compare_(cur->forward[level]->key, key)) {
                cur = cur->forward[level];
            }
        }
        cur = cur->forward[0];
        if (cur && !compare_(key, cur->key) && !compare_(cur->key, key)) {
            result = cur->value;
            return true;
        }
        return false;
    }

    bool contains(const Key& key) const {
        Value value;
        return get(key, value);
    }

    bool erase(const Key& key) {
        vector<Node*> update(max_level_ + 1, 0);
        Node* cur = head_;
        for (std::size_t i = level_ + 1; i > 0; --i) {
            std::size_t level = i - 1;
            while (cur->forward[level] &&
                   compare_(cur->forward[level]->key, key)) {
                cur = cur->forward[level];
            }
            update[level] = cur;
        }
        cur = cur->forward[0];
        if (!cur || compare_(key, cur->key) || compare_(cur->key, key)) {
            return false;
        }
        for (std::size_t i = 0; i <= level_; ++i) {
            if (update[i]->forward[i] != cur) {
                break;
            }
            update[i]->forward[i] = cur->forward[i];
        }
        delete cur;
        --size_;
        while (level_ > 0 && head_->forward[level_] == 0) {
            --level_;
        }
        return true;
    }

    template <class Visitor>
    void for_each(Visitor visitor) const {
        Node* cur = head_->forward[0];
        while (cur) {
            visitor(cur->key, cur->value);
            cur = cur->forward[0];
        }
    }

    bool validate() const {
        Node* cur = head_->forward[0];
        if (!cur) {
            return size_ == 0;
        }
        Key previous = cur->key;
        std::size_t count = 0;
        while (cur) {
            if (count > 0 && !compare_(previous, cur->key)) {
                return false;
            }
            previous = cur->key;
            ++count;
            cur = cur->forward[0];
        }
        return count == size_;
    }

private:
    std::size_t random_level() {
        std::size_t level = 0;
        while ((next_random() & 1u) != 0 && level < max_level_) {
            ++level;
        }
        return level;
    }

    unsigned int next_random() {
        unsigned int x = random_state_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        random_state_ = x;
        return x;
    }

    Node* head_;
    std::size_t max_level_;
    std::size_t level_;
    std::size_t size_;
    Compare compare_;
    unsigned int random_state_;
};

} // namespace mystl

#endif
