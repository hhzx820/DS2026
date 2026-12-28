#ifdef _WIN32
#include <windows.h>
#endif

#include <cctype>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "../../mystl/binary_heap.hpp"
#include "../../mystl/binary_tree.hpp"
#include "../../mystl/bitmap.hpp"

struct HuffNode {
    char letter;
    unsigned long long frequency;
    int id;
    HuffNode() : letter(0), frequency(0), id(0) {}
    HuffNode(char ch, unsigned long long f, int i) : letter(ch), frequency(f), id(i) {}
};

struct HuffCompare {
    bool operator()(const mystl::BinaryNode<HuffNode>* left,
                    const mystl::BinaryNode<HuffNode>* right) const {
        if (left->value.frequency != right->value.frequency) {
            return left->value.frequency > right->value.frequency;
        }
        return left->value.id > right->value.id;
    }
};

class HuffmanCoder {
public:
    HuffmanCoder() : tree_(0) {
        for (int i = 0; i < 26; ++i) {
            frequencies_[i] = 0;
            codes_[i].clear();
        }
    }

    ~HuffmanCoder() {
        delete tree_;
    }

    bool build(const unsigned long long frequencies[26], std::string& error) {
        delete tree_;
        tree_ = 0;
        for (int i = 0; i < 26; ++i) {
            frequencies_[i] = frequencies[i];
            codes_[i].clear();
        }
        unsigned long long total = 0;
        for (int i = 0; i < 26; ++i) {
            total += frequencies_[i];
        }
        if (total == 0) {
            error = "空语料：未找到 A-Z 字母";
            return false;
        }
        if (total > 0x7fffffffffffffffULL) {
            error = "字母总数超出支持范围";
            return false;
        }

        mystl::BinaryHeap<mystl::BinaryNode<HuffNode>*, HuffCompare> heap;
        int next_id = 0;
        for (int i = 0; i < 26; ++i) {
            if (frequencies_[i] == 0) {
                continue;
            }
            HuffNode value(static_cast<char>('a' + i), frequencies_[i], next_id++);
            heap.push(new mystl::BinaryNode<HuffNode>(value));
        }

        while (heap.size() > 1) {
            mystl::BinaryNode<HuffNode>* left = heap.top();
            heap.pop();
            mystl::BinaryNode<HuffNode>* right = heap.top();
            heap.pop();
            HuffNode parent_value(0, left->value.frequency + right->value.frequency, next_id++);
            mystl::BinaryNode<HuffNode>* parent =
                new mystl::BinaryNode<HuffNode>(parent_value);
            parent->left = left;
            parent->right = right;
            heap.push(parent);
        }
        tree_ = new mystl::BinaryTree<HuffNode>(heap.top());
        build_codes(tree_->root(), std::string());
        return true;
    }

    bool empty() const { return tree_ == 0; }
    unsigned long long total_letters() const {
        unsigned long long total = 0;
        for (int i = 0; i < 26; ++i) {
            total += frequencies_[i];
        }
        return total;
    }

    unsigned long long weighted_bits() const {
        unsigned long long total = 0;
        for (int i = 0; i < 26; ++i) {
            total += frequencies_[i] * codes_[i].size();
        }
        return total;
    }

    std::string code_for(char letter) const {
        if (letter >= 'a' && letter <= 'z') {
            return codes_[letter - 'a'];
        }
        return std::string();
    }

    bool encode(const std::string& text, mystl::Bitmap& bits,
                std::string& filtered, std::string& error) const {
        bits.clear();
        filtered.clear();
        if (!tree_) {
            error = "尚未建立 Huffman 树";
            return false;
        }
        for (std::size_t i = 0; i < text.size(); ++i) {
            unsigned char ch = static_cast<unsigned char>(text[i]);
            if (ch >= 'A' && ch <= 'Z') {
                ch = static_cast<unsigned char>(ch - 'A' + 'a');
            }
            if (ch < 'a' || ch > 'z') {
                continue;
            }
            std::string code = codes_[ch - 'a'];
            if (code.empty()) {
                error = std::string("码表未收录字母: ") + static_cast<char>(ch);
                return false;
            }
            filtered.push_back(static_cast<char>(ch));
            for (std::size_t j = 0; j < code.size(); ++j) {
                bits.push_back(code[j] == '1');
            }
        }
        return true;
    }

    bool decode(const mystl::Bitmap& bits, std::string& text, std::string& error) const {
        text.clear();
        if (!tree_) {
            error = "尚未建立 Huffman 树";
            return false;
        }
        if (bits.empty()) {
            return true;
        }
        mystl::BinaryNode<HuffNode>* node = tree_->root();
        if (node->is_leaf()) {
            for (std::size_t i = 0; i < bits.size(); ++i) {
                if (bits.test(i)) {
                    error = "非法位串：单字母码应为 0";
                    return false;
                }
                text.push_back(node->value.letter);
            }
            return true;
        }
        for (std::size_t i = 0; i < bits.size(); ++i) {
            node = bits.test(i) ? node->right : node->left;
            if (!node) {
                error = "非法位串：发现不存在的树边";
                return false;
            }
            if (node->is_leaf()) {
                text.push_back(node->value.letter);
                node = tree_->root();
            }
        }
        if (node != tree_->root()) {
            error = "非法位串：末尾码字被截断";
            return false;
        }
        return true;
    }

    void print_table(std::ostream& out) const {
        out << "字母 频数 码字\n";
        for (int i = 0; i < 26; ++i) {
            if (frequencies_[i] > 0) {
                out << static_cast<char>('a' + i) << " "
                    << frequencies_[i] << " " << codes_[i] << "\n";
            }
        }
        out << "总字母数: " << total_letters() << "\n";
    }

private:
    void build_codes(mystl::BinaryNode<HuffNode>* node, const std::string& prefix) {
        if (!node) {
            return;
        }
        if (node->is_leaf()) {
            int index = node->value.letter - 'a';
            codes_[index] = prefix.empty() ? std::string("0") : prefix;
            return;
        }
        build_codes(node->left, prefix + "0");
        build_codes(node->right, prefix + "1");
    }

    unsigned long long frequencies_[26];
    std::string codes_[26];
    mystl::BinaryTree<HuffNode>* tree_;
};

static bool read_file(const std::string& path, std::string& text, std::string& error) {
    if (path == "-") {
        text.assign(std::istreambuf_iterator<char>(std::cin),
                    std::istreambuf_iterator<char>());
    } else {
        std::ifstream input(path.c_str(), std::ios::binary);
        if (!input) {
            error = "无法打开文件: " + path;
            return false;
        }
        text.assign((std::istreambuf_iterator<char>(input)),
                    std::istreambuf_iterator<char>());
    }
    if (text.size() >= 3 &&
        static_cast<unsigned char>(text[0]) == 0xef &&
        static_cast<unsigned char>(text[1]) == 0xbb &&
        static_cast<unsigned char>(text[2]) == 0xbf) {
        text.erase(0, 3);
    }
    return true;
}

static void count_letters(const std::string& text, unsigned long long counts[26]) {
    for (int i = 0; i < 26; ++i) {
        counts[i] = 0;
    }
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<unsigned char>(ch - 'A' + 'a');
        }
        if (ch >= 'a' && ch <= 'z') {
            ++counts[ch - 'a'];
        }
    }
}

static bool read_avalon(const std::string& path, unsigned long long counts[26],
                        std::string& error) {
    std::string text;
    if (!read_file(path, text, error)) {
        return false;
    }
    for (int i = 0; i < 26; ++i) {
        counts[i] = 0;
    }
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) {
            end = text.size();
        }
        std::string line = text.substr(start, end - start);
        start = end + 1;
        if (line.empty()) {
            continue;
        }
        char letter = 0;
        std::size_t pos = 0;
        while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) {
            ++pos;
        }
        if (pos >= line.size()) {
            continue;
        }
        letter = line[pos];
        if (letter >= 'A' && letter <= 'Z') {
            letter = static_cast<char>(letter - 'A' + 'a');
        }
        if (letter < 'a' || letter > 'z') {
            error = "频率文件格式错误";
            return false;
        }
        ++pos;
        while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) {
            ++pos;
        }
        unsigned long long value = 0;
        bool has_digit = false;
        while (pos < line.size() && std::isdigit(static_cast<unsigned char>(line[pos]))) {
            has_digit = true;
            value = value * 10 + static_cast<unsigned long long>(line[pos] - '0');
            ++pos;
        }
        if (!has_digit) {
            error = "频率文件格式错误";
            return false;
        }
        counts[letter - 'a'] = value;
    }
    return true;
}

static void print_encoding(const HuffmanCoder& coder, const std::string& text) {
    mystl::Bitmap bits;
    std::string filtered;
    std::string error;
    if (!coder.encode(text, bits, filtered, error)) {
        std::cout << "错误: " << error << "\n";
        return;
    }
    coder.print_table(std::cout);
    std::cout << "加权总位数: " << coder.weighted_bits() << "\n";
    std::cout << "待编码文本(过滤并转小写): " << filtered << "\n";
    std::cout << "编码位串: " << bits.to_string() << "\n";
    std::cout << "有效位数: " << bits.size() << "\n";
    std::string decoded;
    if (!coder.decode(bits, decoded, error)) {
        std::cout << "错误: " << error << "\n";
        return;
    }
    std::cout << "解码文本: " << decoded << "\n";
}

static void run_demo() {
    unsigned long long counts[26];
    std::string error;

    std::cout << "=== Huffman 文本编解码演示 ===\n";
    count_letters("aaabbc", counts);
    HuffmanCoder aaabbc;
    if (aaabbc.build(counts, error)) {
        std::cout << "\n[样例1] 语料 aaabbc，编码 aaabbc\n";
        print_encoding(aaabbc, "aaabbc");
    } else {
        std::cout << "错误: " << error << "\n";
    }

    count_letters("aaaa", counts);
    HuffmanCoder single;
    if (single.build(counts, error)) {
        std::cout << "\n[样例2] 单字母语料 aaaa，编码 aa\n";
        print_encoding(single, "aa");
    } else {
        std::cout << "错误: " << error << "\n";
    }

    for (int i = 0; i < 26; ++i) {
        counts[i] = 0;
    }
    HuffmanCoder empty;
    std::cout << "\n[样例3] 空语料\n";
    if (empty.build(counts, error)) {
        std::cout << "不应成功\n";
    } else {
        std::cout << "错误: " << error << "\n";
    }

    count_letters("abc", counts);
    HuffmanCoder partial;
    if (partial.build(counts, error)) {
        std::cout << "\n[样例4] 码表未收录字母\n";
        print_encoding(partial, "abz");
    } else {
        std::cout << "错误: " << error << "\n";
    }
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    bool demo = false;
    std::string corpus_path;
    std::string text_path;
    std::string text_value;
    bool has_text_string = false;
    std::string avalon_path;

    for (int i = 1; i < argc; ++i) {
        std::string option = argv[i];
        if (option == "--demo") {
            demo = true;
        } else if (option == "--corpus" && i + 1 < argc) {
            corpus_path = argv[++i];
        } else if (option == "--text" && i + 1 < argc) {
            text_path = argv[++i];
        } else if (option == "--text-string" && i + 1 < argc) {
            text_value = argv[++i];
            has_text_string = true;
        } else if (option == "--avalon" && i + 1 < argc) {
            avalon_path = argv[++i];
        } else {
            std::cerr << "未知参数: " << option << "\n";
            return 1;
        }
    }

    if (demo || (corpus_path.empty() && avalon_path.empty())) {
        run_demo();
        return 0;
    }

    unsigned long long counts[26];
    std::string error;
    std::string corpus_text;
    if (!avalon_path.empty()) {
        if (!read_avalon(avalon_path, counts, error)) {
            std::cerr << "错误: " << error << "\n";
            return 1;
        }
    } else {
        if (!read_file(corpus_path, corpus_text, error)) {
            std::cerr << "错误: " << error << "\n";
            return 1;
        }
        count_letters(corpus_text, counts);
    }

    HuffmanCoder coder;
    if (!coder.build(counts, error)) {
        std::cerr << "错误: " << error << "\n";
        return 1;
    }

    std::string text;
    if (has_text_string) {
        text = text_value;
    } else if (!text_path.empty()) {
        if (!read_file(text_path, text, error)) {
            std::cerr << "错误: " << error << "\n";
            return 1;
        }
    } else if (!corpus_path.empty()) {
        text = corpus_text;
    } else {
        text = "Dream!";
    }

    print_encoding(coder, text);
    return 0;
}
