#ifndef MYSTL_STACK_HPP
#define MYSTL_STACK_HPP

#include <cstddef>
#include <stdexcept>
#include "vector.hpp"

namespace mystl {

// 栈：以自编顺序表为底层容器，只暴露 push/pop/top 等受限接口。
template <class T>
class stack {
public:
    stack() : data_() {}
    explicit stack(std::size_t n) : data_(n) {}

    bool empty() const { return data_.empty(); }
    std::size_t size() const { return data_.size(); }

    T& top() {
        if (data_.empty()) {
            throw std::out_of_range("mystl::stack::top");
        }
        return data_.back();
    }

    const T& top() const {
        if (data_.empty()) {
            throw std::out_of_range("mystl::stack::top");
        }
        return data_.back();
    }

    void push(const T& value) { data_.push_back(value); }
    void pop() { data_.pop_back(); }
    void clear() { data_.clear(); }
    void reserve(std::size_t n) { data_.reserve(n); }

private:
    vector<T> data_;
};

} // namespace mystl

#endif
