#ifdef _WIN32
#include <windows.h>
#endif

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "../../mystl/sort.hpp"
#include "../../mystl/vector.hpp"

struct Record {
    long long id;
    int station;
    long long error;

    Record() : id(0), station(0), error(0) {}
    Record(long long i, int s, long long e) : id(i), station(s), error(e) {}
};

static long long absolute_error(const Record& record) {
    return record.error < 0 ? -record.error : record.error;
}

struct AbsoluteLess {
    bool operator()(const Record& left, const Record& right) const {
        long long a = absolute_error(left);
        long long b = absolute_error(right);
        if (a != b) {
            return a < b;
        }
        return left.id < right.id;
    }
};

static bool read_records(std::istream& input, mystl::vector<Record>& records,
                         std::string& error) {
    long long n = 0;
    if (!(input >> n) || n < 1) {
        error = "记录数必须为正整数";
        return false;
    }
    if (n > 100000000LL) {
        error = "记录数超出本程序处理范围";
        return false;
    }
    records.clear();
    records.reserve(static_cast<std::size_t>(n));
    mystl::vector<char> seen(static_cast<std::size_t>(n) + 1, 0);
    for (long long i = 0; i < n; ++i) {
        long long id = 0;
        int station = 0;
        long long error_value = 0;
        if (!(input >> id >> station >> error_value)) {
            error = "记录字段不足";
            return false;
        }
        if (id < 1 || id > n || seen[static_cast<std::size_t>(id)]) {
            error = "编号不在 1..n 范围内或重复";
            return false;
        }
        if (station < 1 || station > 64) {
            error = "工位编号不在 1..64 范围内";
            return false;
        }
        seen[static_cast<std::size_t>(id)] = 1;
        records.push_back(Record(id, station, error_value));
    }
    return true;
}

static bool read_file(const std::string& path, mystl::vector<Record>& records,
                      std::string& error) {
    if (path == "-") {
        return read_records(std::cin, records, error);
    }
    std::ifstream input(path.c_str());
    if (!input) {
        error = "无法打开记录文件: " + path;
        return false;
    }
    return read_records(input, records, error);
}

static void write_records(std::ostream& output, const mystl::vector<Record>& records) {
    output << records.size() << "\n";
    for (std::size_t i = 0; i < records.size(); ++i) {
        output << records[i].id << " " << records[i].station << " "
               << records[i].error << "\n";
    }
}

static void print_records(const mystl::vector<Record>& records) {
    for (std::size_t i = 0; i < records.size(); ++i) {
        std::cout << records[i].id << " " << records[i].station << " "
                  << records[i].error << "\n";
    }
}

static void print_summary(const mystl::vector<Record>& records) {
    std::size_t n = records.size();
    std::size_t p50_index = (50 * n + 99) / 100 - 1;
    std::size_t p95_index = (95 * n + 99) / 100 - 1;
    std::size_t p99_index = (99 * n + 99) / 100 - 1;
    std::size_t out_count = 0;
    for (std::size_t i = 0; i < n; ++i) {
        if (absolute_error(records[i]) > 100) {
            ++out_count;
        }
    }
    std::cout << "P50=" << absolute_error(records[p50_index])
              << " P95=" << absolute_error(records[p95_index])
              << " P99=" << absolute_error(records[p99_index])
              << " MAX=" << absolute_error(records[n - 1])
              << " OUT=" << out_count << "\n";
}

static bool verify_sorted(const mystl::vector<Record>& records) {
    AbsoluteLess less;
    for (std::size_t i = 1; i < records.size(); ++i) {
        if (less(records[i], records[i - 1])) {
            return false;
        }
    }
    return true;
}

static void run_demo() {
    mystl::vector<Record> records;
    records.push_back(Record(1, 1, 8));
    records.push_back(Record(2, 2, -1));
    records.push_back(Record(3, 1, 7));
    records.push_back(Record(4, 2, -2));
    records.push_back(Record(5, 1, 6));
    records.push_back(Record(6, 2, -3));
    records.push_back(Record(7, 1, 5));
    records.push_back(Record(8, 2, -4));

    std::cout << "=== 计量检测记录排序演示 ===\n";
    std::cout << "原始绝对误差: ";
    for (std::size_t i = 0; i < records.size(); ++i) {
        if (i > 0) {
            std::cout << " ";
        }
        std::cout << absolute_error(records[i]);
    }
    std::cout << "\n";

    AbsoluteLess less;
    mystl::vector<std::size_t> gaps;
    mystl::shell_gap_sequence(records.size(), gaps);
    mystl::vector<Record> work = records;
    for (std::size_t gi = gaps.size(); gi > 0; --gi) {
        std::size_t gap = gaps[gi - 1];
        for (std::size_t i = gap; i < work.size(); ++i) {
            Record key = work[i];
            std::size_t j = i;
            while (j >= gap && less(key, work[j - gap])) {
                work[j] = work[j - gap];
                j -= gap;
            }
            work[j] = key;
        }
        std::cout << "增量 " << gap << " 后为: ";
        for (std::size_t i = 0; i < work.size(); ++i) {
            if (i > 0) {
                std::cout << " ";
            }
            std::cout << absolute_error(work[i]);
        }
        std::cout << "\n";
    }

    std::cout << "按绝对误差升序的完整清单:\n";
    print_records(work);
    print_summary(work);
}

static void sort_records(const std::string& path, const std::string& output_path,
                         const std::string& algorithm, bool print) {
    mystl::vector<Record> records;
    std::string error;
    if (!read_file(path, records, error)) {
        std::cerr << "错误: " << error << "\n";
        return;
    }
    AbsoluteLess less;
    mystl::SortStats stats;
    if (algorithm == "shell") {
        mystl::shell_sort(records, less, stats);
    } else if (algorithm == "quick") {
        mystl::quick_sort(records, less, stats);
    } else if (algorithm == "merge") {
        mystl::merge_sort(records, less, stats);
    } else if (algorithm == "heap") {
        mystl::heap_sort(records, less, stats);
    } else {
        std::cerr << "错误: 未知排序算法 " << algorithm << "\n";
        return;
    }
    if (!verify_sorted(records)) {
        std::cerr << "错误: 排序结果未通过顺序校验\n";
        return;
    }
    std::cout << "排序完成: 记录数=" << records.size()
              << " 比较次数=" << stats.comparisons
              << " 搬移次数=" << stats.moves << "\n";
    print_summary(records);
    if (!output_path.empty()) {
        std::ofstream output(output_path.c_str());
        if (!output) {
            std::cerr << "错误: 无法写入 " << output_path << "\n";
            return;
        }
        write_records(output, records);
        std::cout << "已写出: " << output_path << "\n";
    }
    if (print) {
        print_records(records);
    }
}

struct RunResult {
    double milliseconds;
    mystl::SortStats stats;
    bool ok;
    RunResult() : milliseconds(0), stats(), ok(false) {}
};

static double median_of_three(double a, double b, double c) {
    if (a > b) {
        std::swap(a, b);
    }
    if (b > c) {
        std::swap(b, c);
    }
    if (a > b) {
        std::swap(a, b);
    }
    return b;
}

static RunResult benchmark_one(const mystl::vector<Record>& original,
                               const std::string& algorithm) {
    RunResult result;
    double times[3] = {0.0, 0.0, 0.0};
    AbsoluteLess less;
    for (int repetition = 0; repetition < 3; ++repetition) {
        mystl::vector<Record> data = original;
        mystl::SortStats stats;
        std::chrono::high_resolution_clock::time_point start =
            std::chrono::high_resolution_clock::now();
        if (algorithm == "insertion") {
            mystl::insertion_sort(data, less, stats);
        } else if (algorithm == "shell") {
            mystl::shell_sort(data, less, stats);
        } else if (algorithm == "quick") {
            mystl::quick_sort(data, less, stats);
        } else if (algorithm == "merge") {
            mystl::merge_sort(data, less, stats);
        } else {
            mystl::heap_sort(data, less, stats);
        }
        std::chrono::high_resolution_clock::time_point end =
            std::chrono::high_resolution_clock::now();
        if (!verify_sorted(data)) {
            return result;
        }
        times[repetition] =
            std::chrono::duration<double, std::milli>(end - start).count();
        if (repetition == 0) {
            result.stats = stats;
        }
    }
    result.milliseconds = median_of_three(times[0], times[1], times[2]);
    result.ok = true;
    return result;
}

static std::string auxiliary_space(const std::string& algorithm) {
    if (algorithm == "merge") {
        return "O(n)";
    }
    if (algorithm == "quick") {
        return "O(log n)";
    }
    return "O(1)";
}

static void run_benchmark(const std::string& directory) {
    const char* sizes[] = {"10000", "100000", "1000000"};
    const char* arrangements[] = {"random", "nearly", "station"};
    const char* algorithms[] = {"shell", "quick", "merge", "heap"};

    std::cout << "规模 排列 算法 比较次数 搬移次数 中位耗时(ms) 辅助空间\n";
    for (int si = 0; si < 3; ++si) {
        for (int oi = 0; oi < 3; ++oi) {
            std::string path = directory + "/readings_" + sizes[si] + "_" +
                               arrangements[oi] + ".txt";
            mystl::vector<Record> records;
            std::string error;
            if (!read_file(path, records, error)) {
                std::cerr << "错误: " << error << "\n";
                return;
            }
            for (int ai = 0; ai < 4; ++ai) {
                RunResult result = benchmark_one(records, algorithms[ai]);
                if (!result.ok) {
                    std::cerr << "错误: 排序结果校验失败 " << path << " "
                              << algorithms[ai] << "\n";
                    return;
                }
                std::cout << sizes[si] << " " << arrangements[oi] << " "
                          << algorithms[ai] << " "
                          << result.stats.comparisons << " "
                          << result.stats.moves << " "
                          << std::fixed << std::setprecision(3)
                          << result.milliseconds << " "
                          << auxiliary_space(algorithms[ai]) << "\n";
            }
            if (si == 0) {
                for (int ai = 0; ai < 1; ++ai) {
                    RunResult result = benchmark_one(records, "insertion");
                    if (!result.ok) {
                        std::cerr << "错误: 插入排序结果校验失败 " << path << "\n";
                        return;
                    }
                    std::cout << sizes[si] << " " << arrangements[oi] << " "
                              << "insertion" << " "
                              << result.stats.comparisons << " "
                              << result.stats.moves << " "
                              << std::fixed << std::setprecision(3)
                              << result.milliseconds << " O(1)\n";
                }
            }
        }
    }
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::string sort_path;
    std::string output_path;
    std::string benchmark_directory;
    std::string algorithm = "quick";
    bool print = false;

    for (int i = 1; i < argc; ++i) {
        std::string option = argv[i];
        if (option == "--demo") {
            continue;
        } else if (option == "--sort" && i + 1 < argc) {
            sort_path = argv[++i];
        } else if (option == "--out" && i + 1 < argc) {
            output_path = argv[++i];
        } else if (option == "--benchmark" && i + 1 < argc) {
            benchmark_directory = argv[++i];
        } else if (option == "--algorithm" && i + 1 < argc) {
            algorithm = argv[++i];
        } else if (option == "--print") {
            print = true;
        } else {
            std::cerr << "未知参数: " << option << "\n";
            return 1;
        }
    }

    if (!benchmark_directory.empty()) {
        run_benchmark(benchmark_directory);
        return 0;
    }
    if (!sort_path.empty()) {
        sort_records(sort_path, output_path, algorithm, print);
        return 0;
    }
    run_demo();
    return 0;
}
