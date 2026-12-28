#ifndef MYSTL_QUEUE_HPP
#define MYSTL_QUEUE_HPP

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace mystl {

// 循环数组队列：用 head/count 描述有效区间，满载时按两倍扩容。
template <class T>
class queue {
public:
    queue() : data_(0), capacity_(0), head_(0), count_(0) {}

    queue(const queue& other) : data_(0), capacity_(0), head_(0), count_(0) {
        if (other.count_ > 0) {
            capacity_ = other.count_;
            data_ = new T[capacity_];
            for (std::size_t i = 0; i < other.count_; ++i) {
                data_[i] = other.data_[(other.head_ + i) % other.capacity_];
            }
            count_ = other.count_;
        }
    }

    queue& operator=(const queue& other) {
        if (this != &other) {
            queue tmp(other);
            swap(tmp);
        }
        return *this;
    }

    ~queue() {
        delete[] data_;
    }

    void swap(queue& other) {
        T* d = data_;
        data_ = other.data_;
        other.data_ = d;
        std::size_t c = capacity_;
        capacity_ = other.capacity_;
        other.capacity_ = c;
        std::size_t h = head_;
        head_ = other.head_;
        other.head_ = h;
        std::size_t n = count_;
        count_ = other.count_;
        other.count_ = n;
    }

    bool empty() const { return count_ == 0; }
    std::size_t size() const { return count_; }

    void clear() {
        head_ = 0;
        count_ = 0;
    }

    T& front() {
        if (count_ == 0) {
            throw std::out_of_range("mystl::queue::front");
        }
        return data_[head_];
    }

    const T& front() const {
        if (count_ == 0) {
            throw std::out_of_range("mystl::queue::front");
        }
        return data_[head_];
    }

    T& back() {
        if (count_ == 0) {
            throw std::out_of_range("mystl::queue::back");
        }
        return data_[(head_ + count_ - 1) % capacity_];
    }

    const T& back() const {
        if (count_ == 0) {
            throw std::out_of_range("mystl::queue::back");
        }
        return data_[(head_ + count_ - 1) % capacity_];
    }

    void push(const T& value) {
        if (count_ == capacity_) {
            grow();
        }
        data_[(head_ + count_) % capacity_] = value;
        ++count_;
    }

    void pop() {
        if (count_ == 0) {
            return;
        }
        head_ = (head_ + 1) % capacity_;
        --count_;
    }

private:
    void grow() {
        std::size_t new_capacity = capacity_ == 0 ? 8 : capacity_ * 2;
        T* new_data = new T[new_capacity];
        for (std::size_t i = 0; i < count_; ++i) {
            new_data[i] = data_[(head_ + i) % capacity_];
        }
        delete[] data_;
        data_ = new_data;
        capacity_ = new_capacity;
        head_ = 0;
    }

    T* data_;
    std::size_t capacity_;
    std::size_t head_;
    std::size_t count_;
};

} // namespace mystl

#endif
