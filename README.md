# DS2026 算法与数据结构课程实验

中国计量大学信息工程学院人工智能系  
课程：算法与数据结构  
姓名：俞伊凯　学号：2500305322　班级：智能3

本仓库包含四个 C++17 应用、自编 `mystl` 容器与核心算法，以及四份 `report.pdf`。程序部分只提交源码和头文件；数据集、IDE 工程、工程压缩包、编译和链接中间文件均不提交。

## 目录结构

```text
DS2026/
|-- README.md
|-- .gitignore
|-- mystl/
|   |-- vector.hpp          动态顺序表
|   |-- list.hpp            双向链表
|   |-- stack.hpp           顺序栈（基于 vector）
|   |-- queue.hpp           循环数组队列
|   |-- bitmap.hpp          位图
|   |-- binary_tree.hpp     二叉树及遍历
|   |-- graph.hpp           邻接矩阵图、BFS、Dijkstra
|   |-- bst.hpp             二叉搜索树
|   |-- avl.hpp             AVL 树
|   |-- splay_tree.hpp      伸展树
|   |-- red_black_tree.hpp  红黑树
|   |-- btree.hpp           B 树
|   |-- hash_table.hpp      拉链法散列表
|   |-- skip_list.hpp       跳表
|   |-- binary_heap.hpp     完全二叉堆（优先级队列）
|   |-- leftist_heap.hpp    左式堆
|   |-- sort.hpp            插入、希尔、快速、归并、堆排序与计数
|   `-- selftest.cpp        自编结构验证入口
|-- exp/
|   |-- exp1/  main.cpp  report.pdf
|   |-- exp2/  main.cpp  report.pdf
|   |-- exp3/  main.cpp  report.pdf
|   `-- exp4/  main.cpp  report.pdf
```

数据包按任务书说明在本地解压，放到 `exp/expN/data/`。这些数据目录已被 `.gitignore` 排除，不在提交范围内。

## 编译环境与命令

源码按 C++17 标准编写，仅依赖 C++ 标准库和仓库内的 `mystl`。使用 g++ 时可在仓库根目录执行：

```bash
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra exp/exp1/main.cpp -o build/exp1
g++ -std=c++17 -O2 -Wall -Wextra exp/exp2/main.cpp -o build/exp2
g++ -std=c++17 -O2 -Wall -Wextra exp/exp3/main.cpp -o build/exp3
g++ -std=c++17 -O2 -Wall -Wextra exp/exp4/main.cpp -o build/exp4
g++ -std=c++17 -O2 -Wall -Wextra mystl/selftest.cpp -o build/selftest
```

Windows 下把输出文件加上 `.exe`。`mystl/` 是头文件库，不需要单独编译；`selftest.cpp` 是统一验证入口。

## 四个演示入口

以下命令均从仓库根目录运行。数据文件路径按本地解压后的位置书写。

### exp1 表达式计算器

```bash
./build/exp1 --demo
./build/exp1 --file exp/exp1/data/expressions.txt
./build/exp1
```

无参数且标准输入是终端时先运行内置演示，再进入交互模式；标准输入被重定向时逐行读取表达式。支持 `--demo` 和 `--file 文件`。内置演示覆盖括号、乘除优先级、除法左结合、小数、除零、括号不匹配、缺操作数、非法字符和一元负号。

### exp2 Huffman 文本编解码

```bash
./build/exp2 --demo
./build/exp2 --corpus exp/exp2/data/training_letters.txt \
  --text-string "We hold these truths"
./build/exp2 --corpus exp/exp2/data/tiny_aaabbc.txt
./build/exp2 --avalon exp/exp2/data/avalon_frequencies.txt \
  --text-string "Dream!"
```

`--corpus` 读取英文语料并统计 A–Z；`--text` 从文件读取待编码文本，`--text-string` 直接给出文本；不提供文本时默认使用语料本身。`--avalon` 读取 26 行“字母 频数”的参考频数文件。输出包括码表、加权总位数、编码位串、有效位数和解码文本。

### exp3 中国计量大学校园导航

```bash
./build/exp3
./build/exp3 --map exp/exp3/data/campus_map.txt --demo
./build/exp3 --map exp/exp3/data/campus_map.txt \
  --queries exp/exp3/data/acceptance_queries.txt
./build/exp3 --map exp/exp3/data/campus_map.txt --interactive
./build/exp3 --map exp/exp3/data/campus_map_unreachable.txt --demo
```

无参数时按内置 8 点小地图演示任务书中的教学算例。指定 `--map` 后，可用 `--demo`、`--queries 文件` 或 `--interactive`。地图使用 `--map -` 可从标准输入读取；`--queries -` 同样从标准输入读取（先读完地图再读查询）。查询格式：

```text
bfs 起点 终点
distance 起点 终点 [经停点]
close 端点 端点
open 端点 端点
help
quit
```

输出地点序列、路段数和总距离；错误包括无效编号、同点、不可达和道路不存在。

### exp4 百万条计量检测记录排序

```bash
./build/exp4
./build/exp4 --demo
./build/exp4 --sort exp/exp4/data/readings_demo.txt --print
./build/exp4 --sort exp/exp4/data/readings_demo.txt \
  --algorithm merge --out exp/exp4/data/sorted_demo.txt
./build/exp4 --benchmark exp/exp4/data/benchmark
```

无参数时运行 8 条记录的演示，打印希尔排序增量 7、3、1 的三趟结果、完整清单和分位数汇总。`--sort` 支持 `quick`（默认）、`shell`、`merge`、`heap`；`--print` 打印完整清单，`--out` 写出完整清单。`--benchmark` 从给定目录读取九份基准文件：

```text
readings_10000_random.txt    readings_10000_nearly.txt    readings_10000_station.txt
readings_100000_random.txt   readings_100000_nearly.txt   readings_100000_station.txt
readings_1000000_random.txt  readings_1000000_nearly.txt  readings_1000000_station.txt
```

基准程序另外在 1 万条的三种排列上运行直接插入排序。每个算法每组数据重复 3 次并取中位数；读文件、复制工作副本、顺序校验和打印均在计时之外。比较次数记录比较器调用次数；搬移次数按记录写入次数统计，交换计 3 次，临时变量和归并临时数组的写入也计入。报告中说明的辅助空间：插入/希尔/堆为 O(1)，快速排序为 O(log n) 递归栈，归并排序为 O(n)。

## mystl 验证入口

```bash
./build/selftest
```

预期的最后一行是：

```text
mystl self-test: all checks passed.
```

自检覆盖顺序表、链表、栈、队列、位图、二叉树、BST、AVL、伸展树、红黑树、B 树、散列表、跳表、完全二叉堆、左式堆、邻接矩阵图以及五种排序的结果校验。实现清单在 `mystl/` 下按文件分列。

## 四个应用与 mystl 的对应关系

| 实验 | 使用的自编结构/算法 |
| --- | --- |
| exp1 表达式计算器 | `stack.hpp` 两个栈；`vector.hpp` 内层存储 |
| exp2 Huffman 编解码 | `binary_tree.hpp`、`binary_heap.hpp`、`bitmap.hpp`、`vector.hpp` |
| exp3 校园导航 | `graph.hpp` 邻接矩阵、`queue.hpp` BFS、`vector.hpp` 路径 |
| exp4 记录排序 | `vector.hpp` 数据副本、`sort.hpp` 五种排序与比较/搬移计数 |

标准库只用于字符串、文件读写、计时、输入解析和测试核对；正式求解路径调用 `mystl` 中的容器与算法。

## 报告

四份报告按统一 Word 模板撰写并导出为 PDF：

```text
exp/exp1/report.pdf
exp/exp2/report.pdf
exp/exp3/report.pdf
exp/exp4/report.pdf
```

报告只放用于说明关键思路的核心代码片段，不粘贴完整源文件。仓库提交内容不包含 `exp/expN/data/`、任何可执行文件或链接中间文件。
