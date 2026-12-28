#ifndef MYSTL_HASH_TABLE_HPP
#define MYSTL_HASH_TABLE_HPP

#include <cstddef>
#include <functional>
#include "vector.hpp"
#include "list.hpp"

namespace mystl {

// 拉链法散列表：桶内用自编双向链表，装填因子超过 3/4 时倍增扩容。
template <class Key, class Value,
          class Hash = std::hash<Key>,
          class Equal = std::equal_to<Key> >
class HashTable {
private:
    struct Entry {
        Key key;
        Value value;
        Entry() : key(), value() {}
        Entry(const Key& k, const Value& v) : key(k), value(v) {}
    };

public:
    explicit HashTable(std::size_t bucket_count = 16)
        : buckets_(normalize(bucket_count)), size_(0), hash_(), equal_() {}

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t bucket_count() const { return buckets_.size(); }

    double load_factor() const {
        return static_cast<double>(size_) / static_cast<double>(buckets_.size());
    }

    void clear() {
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            buckets_[i].clear();
        }
        size_ = 0;
    }

    bool put(const Key& key, const Value& value) {
        std::size_t index = bucket_index(key);
        for (typename list<Entry>::iterator it = buckets_[index].begin();
             it != buckets_[index].end(); ++it) {
            if (equal_(it->key, key)) {
                it->value = value;
                return false;
            }
        }
        if ((size_ + 1) * 4 > buckets_.size() * 3) {
            rehash(buckets_.size() * 2);
            index = bucket_index(key);
        }
        buckets_[index].push_front(Entry(key, value));
        ++size_;
        return true;
    }

    bool get(const Key& key, Value& result) const {
        std::size_t index = bucket_index(key);
        for (typename list<Entry>::const_iterator it = buckets_[index].begin();
             it != buckets_[index].end(); ++it) {
            if (equal_(it->key, key)) {
                result = it->value;
                return true;
            }
        }
        return false;
    }

    bool contains(const Key& key) const {
        Value value;
        return get(key, value);
    }

    bool erase(const Key& key) {
        std::size_t index = bucket_index(key);
        for (typename list<Entry>::iterator it = buckets_[index].begin();
             it != buckets_[index].end(); ++it) {
            if (equal_(it->key, key)) {
                buckets_[index].erase(it);
                --size_;
                return true;
            }
        }
        return false;
    }

    void rehash(std::size_t new_bucket_count) {
        new_bucket_count = normalize(new_bucket_count);
        if (new_bucket_count == buckets_.size()) {
            return;
        }
        vector<Entry> entries;
        entries.reserve(size_);
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            for (typename list<Entry>::iterator it = buckets_[i].begin();
                 it != buckets_[i].end(); ++it) {
                entries.push_back(*it);
            }
        }
        buckets_.clear();
        buckets_.resize(new_bucket_count);
        for (std::size_t i = 0; i < entries.size(); ++i) {
            std::size_t index = hash_(entries[i].key) % buckets_.size();
            buckets_[index].push_front(entries[i]);
        }
    }

    template <class Visitor>
    void for_each(Visitor visitor) const {
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            for (typename list<Entry>::const_iterator it = buckets_[i].begin();
                 it != buckets_[i].end(); ++it) {
                visitor(it->key, it->value);
            }
        }
    }

private:
    static std::size_t normalize(std::size_t count) {
        return count < 4 ? 4 : count;
    }

    std::size_t bucket_index(const Key& key) const {
        return hash_(key) % buckets_.size();
    }

    vector<list<Entry> > buckets_;
    std::size_t size_;
    Hash hash_;
    Equal equal_;
};

} // namespace mystl

#endif
