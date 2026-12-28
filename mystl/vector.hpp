#ifndef MYSTL_VECTOR_HPP
#define MYSTL_VECTOR_HPP

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace mystl {

// 动态顺序表：连续存储、成倍扩容，接口刻意贴近常用 vector 的最小集合。
template <class T>
class vector {
public:
    typedef T value_type;
    typedef T* iterator;
    typedef const T* const_iterator;

    vector() : data_(0), size_(0), capacity_(0) {}

    explicit vector(std::size_t n, const T& value = T())
        : data_(0), size_(0), capacity_(0) {
        if (n > 0) {
            capacity_ = n;
            data_ = new T[capacity_];
            for (std::size_t i = 0; i < n; ++i) {
                data_[i] = value;
            }
            size_ = n;
        }
    }

    vector(const vector& other) : data_(0), size_(0), capacity_(0) {
        reserve(other.size_);
        for (std::size_t i = 0; i < other.size_; ++i) {
            push_back(other.data_[i]);
        }
    }

    vector(vector&& other) : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = 0;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    ~vector() {
        delete[] data_;
    }

    vector& operator=(const vector& other) {
        if (this != &other) {
            vector tmp(other);
            swap(tmp);
        }
        return *this;
    }

    vector& operator=(vector&& other) {
        if (this != &other) {
            delete[] data_;
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.data_ = 0;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    void swap(vector& other) {
        T* d = data_;
        data_ = other.data_;
        other.data_ = d;
        std::size_t s = size_;
        size_ = other.size_;
        other.size_ = s;
        std::size_t c = capacity_;
        capacity_ = other.capacity_;
        other.capacity_ = c;
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    T* data() { return data_; }
    const T* data() const { return data_; }

    iterator begin() { return data_; }
    iterator end() { return data_ + size_; }
    const_iterator begin() const { return data_; }
    const_iterator end() const { return data_ + size_; }

    T& operator[](std::size_t index) { return data_[index]; }
    const T& operator[](std::size_t index) const { return data_[index]; }

    T& at(std::size_t index) {
        if (index >= size_) {
            throw std::out_of_range("mystl::vector::at");
        }
        return data_[index];
    }

    const T& at(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("mystl::vector::at");
        }
        return data_[index];
    }

    T& front() { return data_[0]; }
    const T& front() const { return data_[0]; }
    T& back() { return data_[size_ - 1]; }
    const T& back() const { return data_[size_ - 1]; }

    void clear() {
        size_ = 0;
    }

    void reserve(std::size_t new_capacity) {
        if (new_capacity <= capacity_) {
            return;
        }
        T* new_data = new T[new_capacity];
        for (std::size_t i = 0; i < size_; ++i) {
            new_data[i] = data_[i];
        }
        delete[] data_;
        data_ = new_data;
        capacity_ = new_capacity;
    }

    void shrink_to_fit() {
        if (size_ == capacity_) {
            return;
        }
        if (size_ == 0) {
            delete[] data_;
            data_ = 0;
            capacity_ = 0;
            return;
        }
        T* new_data = new T[size_];
        for (std::size_t i = 0; i < size_; ++i) {
            new_data[i] = data_[i];
        }
        delete[] data_;
        data_ = new_data;
        capacity_ = size_;
    }

    void push_back(const T& value) {
        if (size_ == capacity_) {
            std::size_t new_capacity = capacity_ == 0 ? 8 : capacity_ * 2;
            reserve(new_capacity);
        }
        data_[size_++] = value;
    }

    void pop_back() {
        if (size_ > 0) {
            --size_;
        }
    }

    void resize(std::size_t new_size, const T& value = T()) {
        if (new_size > size_) {
            reserve(new_size);
            while (size_ < new_size) {
                data_[size_++] = value;
            }
        } else {
            size_ = new_size;
        }
    }

    void assign(std::size_t n, const T& value) {
        clear();
        reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            push_back(value);
        }
    }

    iterator insert(iterator position, const T& value) {
        std::size_t index = static_cast<std::size_t>(position - data_);
        push_back(value);
        for (std::size_t i = size_ - 1; i > index; --i) {
            data_[i] = data_[i - 1];
        }
        data_[index] = value;
        return data_ + index;
    }

    iterator erase(iterator position) {
        std::size_t index = static_cast<std::size_t>(position - data_);
        for (std::size_t i = index; i + 1 < size_; ++i) {
            data_[i] = data_[i + 1];
        }
        --size_;
        return data_ + index;
    }

private:
    T* data_;
    std::size_t size_;
    std::size_t capacity_;
};

} // namespace mystl

#endif
