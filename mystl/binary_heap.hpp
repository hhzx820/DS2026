#ifndef MYSTL_BINARY_HEAP_HPP
#define MYSTL_BINARY_HEAP_HPP

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include "vector.hpp"

namespace mystl {

// 完全二叉堆。Compare(a,b)==true 表示 a 的优先级低于 b，默认得到最小堆。
template <class T, class Compare = std::greater<T> >
class BinaryHeap {
public:
    BinaryHeap() : data_(), compare_() {}
    explicit BinaryHeap(const Compare& compare) : data_(), compare_(compare) {}

    bool empty() const { return data_.empty(); }
    std::size_t size() const { return data_.size(); }

    void reserve(std::size_t n) { data_.reserve(n); }

    const T& top() const {
        if (data_.empty()) {
            throw std::out_of_range("mystl::BinaryHeap::top");
        }
        return data_[0];
    }

    void clear() { data_.clear(); }

    void push(const T& value) {
        data_.push_back(value);
        sift_up(data_.size() - 1);
    }

    void pop() {
        if (data_.empty()) {
            return;
        }
        std::size_t last = data_.size() - 1;
        if (last != 0) {
            std::swap(data_[0], data_[last]);
        }
        data_.pop_back();
        if (!data_.empty()) {
            sift_down(0);
        }
    }

    // 在线性时间内把现有数组整理成堆。
    void heapify() {
        if (data_.size() < 2) {
            return;
        }
        std::size_t i = data_.size() / 2;
        while (i > 0) {
            --i;
            sift_down(i);
        }
    }

    void build(const vector<T>& values) {
        data_ = values;
        heapify();
    }

private:
    void sift_up(std::size_t index) {
        while (index > 0) {
            std::size_t parent = (index - 1) / 2;
            if (!compare_(data_[parent], data_[index])) {
                break;
            }
            std::swap(data_[index], data_[parent]);
            index = parent;
        }
    }

    void sift_down(std::size_t index) {
        std::size_t n = data_.size();
        while (true) {
            std::size_t left = index * 2 + 1;
            if (left >= n) {
                break;
            }
            std::size_t right = left + 1;
            std::size_t smallest = left;
            if (right < n && compare_(data_[left], data_[right])) {
                smallest = right;
            }
            if (!compare_(data_[index], data_[smallest])) {
                break;
            }
            std::swap(data_[index], data_[smallest]);
            index = smallest;
        }
    }

    vector<T> data_;
    Compare compare_;
};

} // namespace mystl

#endif
