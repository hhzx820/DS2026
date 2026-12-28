#ifndef MYSTL_BITMAP_HPP
#define MYSTL_BITMAP_HPP

#include <cstddef>
#include <stdexcept>
#include <string>
#include "vector.hpp"

namespace mystl {

// 位图：每个 64 位字存 64 个位，低编号位对应字内低位。
class Bitmap {
public:
    Bitmap() : words_(), bit_count_(0) {}
    explicit Bitmap(std::size_t n) : words_((n + 63) / 64, 0), bit_count_(n) {}

    std::size_t size() const { return bit_count_; }
    bool empty() const { return bit_count_ == 0; }

    void resize(std::size_t n) {
        std::size_t words = (n + 63) / 64;
        words_.resize(words, 0);
        bit_count_ = n;
        trim_unused_bits();
    }

    void clear() {
        for (std::size_t i = 0; i < words_.size(); ++i) {
            words_[i] = 0;
        }
        bit_count_ = 0;
        words_.clear();
    }

    void reserve(std::size_t n) {
        std::size_t words = (n + 63) / 64;
        words_.reserve(words);
    }

    void push_back(bool value) {
        if (bit_count_ == words_.size() * 64) {
            words_.push_back(0);
        }
        if (value) {
            words_[bit_count_ / 64] |= (static_cast<unsigned long long>(1) << (bit_count_ % 64));
        }
        ++bit_count_;
    }

    bool test(std::size_t index) const {
        if (index >= bit_count_) {
            throw std::out_of_range("mystl::Bitmap::test");
        }
        return (words_[index / 64] & (static_cast<unsigned long long>(1) << (index % 64))) != 0;
    }

    bool operator[](std::size_t index) const { return test(index); }

    void set(std::size_t index) {
        check_index(index);
        words_[index / 64] |= (static_cast<unsigned long long>(1) << (index % 64));
    }

    void reset(std::size_t index) {
        check_index(index);
        words_[index / 64] &= ~(static_cast<unsigned long long>(1) << (index % 64));
    }

    std::size_t count() const {
        std::size_t total = 0;
        for (std::size_t i = 0; i < words_.size(); ++i) {
            unsigned long long x = words_[i];
            while (x != 0) {
                x &= (x - 1);
                ++total;
            }
        }
        return total;
    }

    std::string to_string() const {
        std::string out;
        out.reserve(bit_count_);
        for (std::size_t i = 0; i < bit_count_; ++i) {
            out.push_back(test(i) ? '1' : '0');
        }
        return out;
    }

private:
    void check_index(std::size_t index) const {
        if (index >= bit_count_) {
            throw std::out_of_range("mystl::Bitmap::index");
        }
    }

    void trim_unused_bits() {
        if (bit_count_ % 64 != 0) {
            unsigned long long mask = (static_cast<unsigned long long>(1) << (bit_count_ % 64)) - 1;
            words_[words_.size() - 1] &= mask;
        }
    }

    vector<unsigned long long> words_;
    std::size_t bit_count_;
};

} // namespace mystl

#endif
