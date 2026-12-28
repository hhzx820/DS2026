#ifndef MYSTL_SORT_HPP
#define MYSTL_SORT_HPP

#include <cstddef>
#include <functional>
#include <utility>
#include "vector.hpp"

namespace mystl {

struct SortStats {
    unsigned long long comparisons;
    unsigned long long moves;
    SortStats() : comparisons(0), moves(0) {}
};

template <class T, class Compare>
inline bool record_less(const T& left, const T& right, Compare& compare, SortStats& stats) {
    ++stats.comparisons;
    return compare(left, right);
}

template <class T>
inline void swap_records(T& left, T& right, SortStats& stats) {
    T temp = left;
    left = right;
    right = temp;
    stats.moves += 3;
}

// 直接插入排序。移动次数包含把待插入记录复制到临时变量、搬移和最终写回。
template <class T, class Compare>
void insertion_sort(vector<T>& data, Compare compare, SortStats& stats) {
    std::size_t n = data.size();
    for (std::size_t i = 1; i < n; ++i) {
        T key = data[i];
        ++stats.moves;
        std::size_t j = i;
        while (j > 0 && record_less(key, data[j - 1], compare, stats)) {
            data[j] = data[j - 1];
            ++stats.moves;
            --j;
        }
        data[j] = key;
        ++stats.moves;
    }
}

template <class T, class Compare>
void insertion_sort(vector<T>& data, Compare compare) {
    SortStats ignored;
    insertion_sort(data, compare, ignored);
}

// 教材的 2^k-1 增量：1、3、7、15……，从小于 n 的最大增量开始。
inline void shell_gap_sequence(std::size_t n, vector<std::size_t>& gaps) {
    gaps.clear();
    std::size_t h = 1;
    while (h < n) {
        gaps.push_back(h);
        h = h * 2 + 1;
    }
}

template <class T, class Compare>
void shell_sort(vector<T>& data, Compare compare, SortStats& stats) {
    std::size_t n = data.size();
    if (n < 2) {
        return;
    }
    vector<std::size_t> gaps;
    shell_gap_sequence(n, gaps);
    for (std::size_t index = gaps.size(); index > 0; --index) {
        std::size_t gap = gaps[index - 1];
        for (std::size_t i = gap; i < n; ++i) {
            T key = data[i];
            ++stats.moves;
            std::size_t j = i;
            while (j >= gap && record_less(key, data[j - gap], compare, stats)) {
                data[j] = data[j - gap];
                ++stats.moves;
                j -= gap;
            }
            data[j] = key;
            ++stats.moves;
        }
    }
}

template <class T, class Compare>
void shell_sort(vector<T>& data, Compare compare) {
    SortStats ignored;
    shell_sort(data, compare, ignored);
}

template <class T, class Compare>
void median_of_three(vector<T>& data, std::size_t low, std::size_t mid,
                     std::size_t high, Compare& compare, SortStats& stats) {
    if (record_less(data[mid], data[low], compare, stats)) {
        swap_records(data[mid], data[low], stats);
    }
    if (record_less(data[high], data[low], compare, stats)) {
        swap_records(data[high], data[low], stats);
    }
    if (record_less(data[high], data[mid], compare, stats)) {
        swap_records(data[high], data[mid], stats);
    }
}

template <class T, class Compare>
void quick_sort_range(vector<T>& data, std::size_t low, std::size_t high,
                      Compare& compare, SortStats& stats) {
    while (low < high) {
        if (high - low < 16) {
            // 小区间用插入排序，减少递归和划分开销。
            for (std::size_t i = low + 1; i <= high; ++i) {
                T key = data[i];
                ++stats.moves;
                std::size_t j = i;
                while (j > low && record_less(key, data[j - 1], compare, stats)) {
                    data[j] = data[j - 1];
                    ++stats.moves;
                    --j;
                }
                data[j] = key;
                ++stats.moves;
            }
            return;
        }
        std::size_t mid = low + (high - low) / 2;
        median_of_three(data, low, mid, high, compare, stats);
        T pivot = data[mid];
        ++stats.moves;
        std::size_t left = low;
        std::size_t right = high;
        while (left <= right) {
            while (record_less(data[left], pivot, compare, stats)) {
                ++left;
            }
            while (record_less(pivot, data[right], compare, stats)) {
                --right;
            }
            if (left <= right) {
                swap_records(data[left], data[right], stats);
                ++left;
                if (right == 0) {
                    break;
                }
                --right;
            }
        }
        // 先处理较短的一侧，保证递归深度为 O(log n)。
        if (right < low) {
            low = left;
        } else if (left > high) {
            high = right;
        } else if (left - low < high - right) {
            quick_sort_range(data, low, right, compare, stats);
            low = left;
        } else {
            quick_sort_range(data, left, high, compare, stats);
            high = right;
        }
    }
}

template <class T, class Compare>
void quick_sort(vector<T>& data, Compare compare, SortStats& stats) {
    if (data.size() < 2) {
        return;
    }
    quick_sort_range(data, 0, data.size() - 1, compare, stats);
}

template <class T, class Compare>
void quick_sort(vector<T>& data, Compare compare) {
    SortStats ignored;
    quick_sort(data, compare, ignored);
}

template <class T, class Compare>
void merge_range(vector<T>& data, vector<T>& buffer, std::size_t low, std::size_t high,
                 Compare& compare, SortStats& stats) {
    if (high - low < 32) {
        for (std::size_t i = low + 1; i <= high; ++i) {
            T key = data[i];
            ++stats.moves;
            std::size_t j = i;
            while (j > low && record_less(key, data[j - 1], compare, stats)) {
                data[j] = data[j - 1];
                ++stats.moves;
                --j;
            }
            data[j] = key;
            ++stats.moves;
        }
        return;
    }
    std::size_t mid = low + (high - low) / 2;
    merge_range(data, buffer, low, mid, compare, stats);
    merge_range(data, buffer, mid + 1, high, compare, stats);

    std::size_t i = low;
    std::size_t j = mid + 1;
    std::size_t k = low;
    while (i <= mid && j <= high) {
        // 相等时取左半区，保持稳定性。
        if (!record_less(data[j], data[i], compare, stats)) {
            buffer[k] = data[i];
            ++i;
        } else {
            buffer[k] = data[j];
            ++j;
        }
        ++k;
        ++stats.moves;
    }
    while (i <= mid) {
        buffer[k] = data[i];
        ++i;
        ++k;
        ++stats.moves;
    }
    while (j <= high) {
        buffer[k] = data[j];
        ++j;
        ++k;
        ++stats.moves;
    }
    for (std::size_t p = low; p <= high; ++p) {
        data[p] = buffer[p];
        ++stats.moves;
    }
}

template <class T, class Compare>
void merge_sort(vector<T>& data, Compare compare, SortStats& stats) {
    if (data.size() < 2) {
        return;
    }
    vector<T> buffer(data.size());
    merge_range(data, buffer, 0, data.size() - 1, compare, stats);
}

template <class T, class Compare>
void merge_sort(vector<T>& data, Compare compare) {
    SortStats ignored;
    merge_sort(data, compare, ignored);
}

template <class T, class Compare>
void heap_sift_down(vector<T>& data, std::size_t root, std::size_t end,
                    Compare& compare, SortStats& stats) {
    while (true) {
        std::size_t child = root * 2 + 1;
        if (child >= end) {
            break;
        }
        if (child + 1 < end &&
            record_less(data[child], data[child + 1], compare, stats)) {
            ++child;
        }
        if (!record_less(data[root], data[child], compare, stats)) {
            break;
        }
        swap_records(data[root], data[child], stats);
        root = child;
    }
}

template <class T, class Compare>
void heap_sort(vector<T>& data, Compare compare, SortStats& stats) {
    std::size_t n = data.size();
    if (n < 2) {
        return;
    }
    std::size_t i = n / 2;
    while (i > 0) {
        --i;
        heap_sift_down(data, i, n, compare, stats);
    }
    std::size_t end = n;
    while (end > 1) {
        --end;
        swap_records(data[0], data[end], stats);
        heap_sift_down(data, 0, end, compare, stats);
    }
}

template <class T, class Compare>
void heap_sort(vector<T>& data, Compare compare) {
    SortStats ignored;
    heap_sort(data, compare, ignored);
}

} // namespace mystl

#endif
