#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "avl.hpp"
#include "binary_heap.hpp"
#include "binary_tree.hpp"
#include "bitmap.hpp"
#include "bst.hpp"
#include "btree.hpp"
#include "graph.hpp"
#include "hash_table.hpp"
#include "leftist_heap.hpp"
#include "list.hpp"
#include "queue.hpp"
#include "red_black_tree.hpp"
#include "skip_list.hpp"
#include "sort.hpp"
#include "splay_tree.hpp"
#include "stack.hpp"
#include "vector.hpp"

using namespace mystl;

static int failures = 0;

static void check(bool condition, const char* message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << "\n";
    }
}

static unsigned int next_value(unsigned int& state) {
    state = state * 1103515245u + 12345u;
    return state;
}

template <class Tree>
static void test_search_tree(const char* name) {
    Tree tree;
    for (int i = 0; i < 300; ++i) {
        check(tree.insert((i * 37) % 301), name);
    }
    check(tree.size() == 300, name);
    check(tree.validate(), name);
    for (int i = 0; i < 300; ++i) {
        check(tree.contains((i * 37) % 301), name);
    }
    for (int i = 0; i < 100; ++i) {
        check(tree.erase((i * 37) % 301), name);
    }
    check(tree.size() == 200, name);
    check(tree.validate(), name);
    vector<int> values;
    tree.collect(values);
    for (std::size_t i = 1; i < values.size(); ++i) {
        check(values[i - 1] < values[i], name);
    }
}

int main() {
    // 顺序容器
    vector<int> v;
    for (int i = 0; i < 1000; ++i) {
        v.push_back(i);
    }
    check(v.size() == 1000 && v[999] == 999, "vector push/access");
    v.erase(v.begin() + 10);
    check(v.size() == 999 && v[10] == 11, "vector erase");
    v.resize(5);
    check(v.size() == 5 && v.back() == 4, "vector resize");

    list<int> linked;
    for (int i = 0; i < 100; ++i) {
        linked.push_back(i);
    }
    linked.push_front(-1);
    check(linked.size() == 101 && linked.front() == -1, "list push");
    linked.erase(++linked.begin());
    check(linked.size() == 100, "list erase");

    stack<int> st;
    for (int i = 0; i < 10; ++i) {
        st.push(i);
    }
    check(st.top() == 9 && st.size() == 10, "stack");
    st.pop();
    check(st.top() == 8, "stack pop");

    queue<int> qu;
    for (int i = 0; i < 1000; ++i) {
        qu.push(i);
    }
    for (int i = 0; i < 500; ++i) {
        check(qu.front() == i, "queue fifo");
        qu.pop();
    }
    check(qu.size() == 500, "queue size");

    Bitmap bitmap;
    for (int i = 0; i < 130; ++i) {
        bitmap.push_back(i % 3 == 0);
    }
    check(bitmap.size() == 130, "bitmap size");
    check(bitmap.count() == 44, "bitmap count");
    bitmap.resize(131);
    bitmap.set(130);
    check(bitmap.test(130), "bitmap set");
    bitmap.reset(0);
    check(!bitmap.test(0), "bitmap reset");

    // 二叉树
    BinaryNode<int>* root = new BinaryNode<int>(1);
    root->left = new BinaryNode<int>(2);
    root->right = new BinaryNode<int>(3);
    BinaryTree<int> binary_tree(root);
    check(binary_tree.size() == 3 && binary_tree.height() == 2, "binary tree");
    int sum = 0;
    binary_tree.inorder([&sum](BinaryNode<int>* node) { sum += node->value; });
    check(sum == 6, "binary tree visit");

    // 搜索树、散列表、跳表
    test_search_tree<BST<int> >("BST");
    test_search_tree<AVLTree<int> >("AVL");
    test_search_tree<SplayTree<int> >("Splay");
    test_search_tree<RedBlackTree<int> >("RedBlack");

    BTree<int, 3> btree;
    for (int i = 0; i < 500; ++i) {
        btree.insert((i * 53) % 501);
    }
    check(btree.size() == 500, "BTree insert");
    check(btree.validate(), "BTree validate");
    for (int i = 0; i < 200; ++i) {
        check(btree.erase((i * 53) % 501), "BTree erase");
    }
    check(btree.size() == 300, "BTree size");
    check(btree.validate(), "BTree validate after erase");
    for (int i = 200; i < 500; ++i) {
        check(btree.contains((i * 53) % 501), "BTree contains");
    }

    HashTable<int, std::string> hash;
    for (int i = 0; i < 1000; ++i) {
        hash.put(i, "value");
    }
    check(hash.size() == 1000, "hash size");
    std::string value;
    check(hash.get(777, value) && value == "value", "hash get");
    check(hash.erase(777) && !hash.contains(777), "hash erase");

    SkipList<int, int> skip;
    for (int i = 0; i < 1000; ++i) {
        skip.insert((i * 97) % 1009, i);
    }
    check(skip.size() == 1000 && skip.validate(), "skip list");
    check(skip.contains(0), "skip contains");
    check(skip.erase(0), "skip erase");

    // 堆
    unsigned int state = 11;
    BinaryHeap<int> heap;
    state = 7;
    for (int i = 0; i < 1000; ++i) {
        heap.push(static_cast<int>(next_value(state) % 10000));
    }
    int last = -1;
    while (!heap.empty()) {
        check(heap.top() >= last, "binary heap order");
        last = heap.top();
        heap.pop();
    }

    LeftistHeap<int> leftist;
    state = 11;
    for (int i = 0; i < 1000; ++i) {
        leftist.push(static_cast<int>(next_value(state) % 10000));
    }
    last = -1;
    while (!leftist.empty()) {
        check(leftist.top() >= last, "leftist heap order");
        last = leftist.top();
        leftist.pop();
    }

    // 邻接矩阵图
    MatrixGraph graph(4);
    graph.addUndirectedEdge(0, 1, 2);
    graph.addUndirectedEdge(1, 2, 3);
    graph.addUndirectedEdge(2, 3, 4);
    graph.addUndirectedEdge(0, 2, 10);
    vector<std::size_t> path;
    std::size_t hops = 0;
    long long distance = 0;
    check(graph.bfs(0, 3, path, hops) && hops == 2, "graph bfs");
    check(graph.dijkstra(0, 3, path, distance) && distance == 9, "graph dijkstra");
    check(graph.closeEdge(1, 2), "graph close");
    check(graph.dijkstra(0, 3, path, distance) && distance == 14, "graph closed path");
    check(graph.openEdge(1, 2), "graph open");
    check(graph.dijkstra(0, 3, path, distance) && distance == 9, "graph reopened path");

    // 四种排序与标准库结果比对
    vector<int> base;
    state = 12345;
    for (int i = 0; i < 2000; ++i) {
        base.push_back(static_cast<int>(next_value(state) % 20000));
    }
    std::vector<int> expected(base.begin(), base.end());
    std::sort(expected.begin(), expected.end());
    for (int algorithm = 0; algorithm < 4; ++algorithm) {
        vector<int> data = base;
        SortStats stats;
        if (algorithm == 0) {
            insertion_sort(data, std::less<int>(), stats);
        } else if (algorithm == 1) {
            shell_sort(data, std::less<int>(), stats);
        } else if (algorithm == 2) {
            quick_sort(data, std::less<int>(), stats);
        } else {
            merge_sort(data, std::less<int>(), stats);
        }
        check(data.size() == expected.size(), "sort size");
        for (std::size_t i = 0; i < data.size(); ++i) {
            if (data[i] != expected[i]) {
                check(false, "sort order");
                break;
            }
        }
        check(stats.moves > 0, "sort moves");
    }
    vector<int> heap_data = base;
    heap_sort(heap_data, std::less<int>());
    for (std::size_t i = 0; i < heap_data.size(); ++i) {
        if (heap_data[i] != expected[i]) {
            check(false, "heap sort order");
            break;
        }
    }

    if (failures == 0) {
        std::cout << "mystl self-test: all checks passed.\n";
        return 0;
    }
    std::cerr << "mystl self-test: " << failures << " failure(s).\n";
    return 1;
}
