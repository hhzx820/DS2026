#ifdef _WIN32
#include <windows.h>
#endif

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../../mystl/graph.hpp"
#include "../../mystl/vector.hpp"

struct Location {
    std::string id;
    std::string name;
};

class CampusNavigator {
public:
    CampusNavigator() : graph_(0), locations_() {}

    bool build(std::istream& input, std::string& error) {
        std::string line;
        if (!std::getline(input, line)) {
            error = "地图文件为空";
            return false;
        }
        std::istringstream header(line);
        std::size_t n = 0;
        std::size_t m = 0;
        if (!(header >> n >> m) || n == 0) {
            error = "地图首行应为地点数和道路数";
            return false;
        }
        locations_.clear();
        locations_.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            if (!std::getline(input, line)) {
                error = "地点记录不足";
                return false;
            }
            std::istringstream record(line);
            Location location;
            if (!(record >> location.id >> location.name)) {
                error = "地点记录格式错误";
                return false;
            }
            locations_.push_back(location);
        }
        graph_ = mystl::MatrixGraph(n);
        for (std::size_t i = 0; i < m; ++i) {
            if (!std::getline(input, line)) {
                error = "道路记录不足";
                return false;
            }
            std::istringstream record(line);
            std::string first;
            std::string second;
            long long distance = 0;
            if (!(record >> first >> second >> distance)) {
                error = "道路记录格式错误";
                return false;
            }
            int u = find_index(first);
            int v = find_index(second);
            if (u < 0 || v < 0) {
                error = "道路端点编号不存在";
                return false;
            }
            if (distance <= 0) {
                error = "道路距离必须为正整数";
                return false;
            }
            graph_.addUndirectedEdge(static_cast<std::size_t>(u),
                                     static_cast<std::size_t>(v), distance);
        }
        return true;
    }

    bool execute(const std::string& line, std::ostream& out, std::string& error) {
        std::string command;
        std::istringstream parser(line);
        if (!(parser >> command)) {
            return true;
        }
        if (command[0] == '#') {
            return true;
        }
        if (command == "help") {
            out << "可用命令: bfs 起点 终点 | distance 起点 终点 [经停] | "
                   "close 端点 端点 | open 端点 端点 | help | quit\n";
            return true;
        }
        if (command == "quit" || command == "exit") {
            return false;
        }
        if (command == "bfs") {
            std::string source_id;
            std::string target_id;
            if (!(parser >> source_id >> target_id)) {
                error = "bfs 命令需要起点和终点";
                return false;
            }
            int source = find_index(source_id);
            int target = find_index(target_id);
            if (source < 0 || target < 0) {
                error = "无效地点编号";
                return false;
            }
            mystl::vector<std::size_t> path;
            std::size_t hops = 0;
            if (!graph_.bfs(static_cast<std::size_t>(source),
                            static_cast<std::size_t>(target), path, hops)) {
                error = "不可达";
                return false;
            }
            out << "[BFS] ";
            print_path(path, out);
            out << "\n  路段数: " << hops
                << ", 总距离: " << graph_.pathDistance(path) << " 米\n";
            return true;
        }
        if (command == "distance") {
            std::string source_id;
            std::string target_id;
            std::string via_id;
            if (!(parser >> source_id >> target_id)) {
                error = "distance 命令需要起点和终点";
                return false;
            }
            bool has_via = static_cast<bool>(parser >> via_id);
            int source = find_index(source_id);
            int target = find_index(target_id);
            int via = has_via ? find_index(via_id) : -1;
            if (source < 0 || target < 0 || (has_via && via < 0)) {
                error = "无效地点编号";
                return false;
            }
            mystl::vector<std::size_t> path;
            long long distance = 0;
            if (!has_via) {
                if (!graph_.dijkstra(static_cast<std::size_t>(source),
                                     static_cast<std::size_t>(target),
                                     path, distance)) {
                    error = "不可达";
                    return false;
                }
            } else {
                mystl::vector<std::size_t> first;
                mystl::vector<std::size_t> second;
                long long first_distance = 0;
                long long second_distance = 0;
                if (!graph_.dijkstra(static_cast<std::size_t>(source),
                                     static_cast<std::size_t>(via),
                                     first, first_distance) ||
                    !graph_.dijkstra(static_cast<std::size_t>(via),
                                     static_cast<std::size_t>(target),
                                     second, second_distance)) {
                    error = "不可达";
                    return false;
                }
                for (std::size_t i = 0; i < first.size(); ++i) {
                    path.push_back(first[i]);
                }
                for (std::size_t i = 1; i < second.size(); ++i) {
                    path.push_back(second[i]);
                }
                distance = first_distance + second_distance;
            }
            out << "[Dijkstra] ";
            print_path(path, out);
            out << "\n  路段数: " << (path.size() > 0 ? path.size() - 1 : 0)
                << ", 总距离: " << distance << " 米";
            if (has_via) {
                out << ", 经停: " << locations_[via].id << " " << locations_[via].name;
            }
            out << "\n";
            return true;
        }
        if (command == "close" || command == "open") {
            std::string first_id;
            std::string second_id;
            if (!(parser >> first_id >> second_id)) {
                error = command + " 命令需要两个端点编号";
                return false;
            }
            int first = find_index(first_id);
            int second = find_index(second_id);
            if (first < 0 || second < 0) {
                error = "无效地点编号";
                return false;
            }
            bool changed = command == "close"
                ? graph_.closeEdge(static_cast<std::size_t>(first),
                                   static_cast<std::size_t>(second))
                : graph_.openEdge(static_cast<std::size_t>(first),
                                  static_cast<std::size_t>(second));
            if (!changed) {
                error = "该道路不存在";
                return false;
            }
            out << (command == "close" ? "已关闭道路: " : "已恢复道路: ")
                << locations_[first].id << "-" << locations_[second].id << "\n";
            return true;
        }
        error = "未知查询命令: " + command;
        return false;
    }

    void run_demo() {
        std::vector<std::string> queries;
        queries.push_back("bfs 01 08");
        queries.push_back("distance 01 08");
        queries.push_back("distance 01 08 02");
        queries.push_back("close 09 30");
        queries.push_back("distance 01 08");
        queries.push_back("distance 08 01");
        queries.push_back("open 09 30");
        queries.push_back("distance 01 08");
        queries.push_back("bfs 02 02");
        queries.push_back("distance 02 02");
        queries.push_back("bfs 99 08");
        if (has_location("15") && !reachable("01", "15")) {
            queries.push_back("bfs 01 15");
        }
        std::cout << "=== 校园导航演示 ===\n";
        for (std::size_t i = 0; i < queries.size(); ++i) {
            std::string error;
            std::cout << "查询: " << queries[i] << "\n";
            if (!execute(queries[i], std::cout, error)) {
                std::cout << "错误: " << error << "\n";
            }
        }
    }

    const mystl::vector<Location>& locations() const { return locations_; }

private:
    bool has_location(const std::string& id) const {
        return find_index(id) >= 0;
    }

    bool reachable(const std::string& source_id, const std::string& target_id) const {
        int source = find_index(source_id);
        int target = find_index(target_id);
        if (source < 0 || target < 0) {
            return false;
        }
        mystl::vector<std::size_t> path;
        std::size_t hops = 0;
        return graph_.bfs(static_cast<std::size_t>(source),
                          static_cast<std::size_t>(target), path, hops);
    }

    int find_index(const std::string& id) const {
        for (std::size_t i = 0; i < locations_.size(); ++i) {
            if (locations_[i].id == id) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    void print_path(const mystl::vector<std::size_t>& path, std::ostream& out) const {
        for (std::size_t i = 0; i < path.size(); ++i) {
            if (i > 0) {
                out << " -> ";
            }
            out << locations_[path[i]].id << " " << locations_[path[i]].name;
        }
    }

    mystl::MatrixGraph graph_;
    mystl::vector<Location> locations_;
};

static const char* MINI_MAP =
    "8 8\n"
    "01 西区正门\n"
    "02 明德南楼\n"
    "04 闻厅\n"
    "06 翔宇楼\n"
    "08 逸夫图书馆\n"
    "09 方圆广场\n"
    "30 方圆广场北侧路口\n"
    "15 天健体育馆\n"
    "01 02 90\n"
    "02 04 55\n"
    "04 09 80\n"
    "01 09 150\n"
    "09 30 75\n"
    "30 08 85\n"
    "01 06 100\n"
    "06 08 340\n";

static bool read_map(const std::string& path, std::istream*& stream,
                     std::ifstream& file, std::string& error) {
    if (path == "-") {
        stream = &std::cin;
        return true;
    }
    file.open(path.c_str());
    if (!file) {
        error = "无法打开地图文件: " + path;
        return false;
    }
    stream = &file;
    return true;
}

static int run_queries(std::istream& input, CampusNavigator& navigator, bool show_prompt) {
    std::string line;
    while (std::getline(input, line)) {
        if (show_prompt) {
            std::cout << "> " << line << "\n";
        }
        bool keep_running = true;
        if (line == "quit" || line == "exit") {
            keep_running = false;
        }
        if (!keep_running) {
            break;
        }
        std::string error;
        if (!navigator.execute(line, std::cout, error)) {
            if (line == "quit" || line == "exit") {
                break;
            }
            std::cout << "错误: " << error << "\n";
        }
    }
    return 0;
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::string map_path;
    std::string query_path;
    bool demo = false;
    bool interactive = false;

    for (int i = 1; i < argc; ++i) {
        std::string option = argv[i];
        if (option == "--map" && i + 1 < argc) {
            map_path = argv[++i];
        } else if (option == "--queries" && i + 1 < argc) {
            query_path = argv[++i];
        } else if (option == "--demo") {
            demo = true;
        } else if (option == "--interactive") {
            interactive = true;
        } else {
            std::cerr << "未知参数: " << option << "\n";
            return 1;
        }
    }

    CampusNavigator navigator;
    if (map_path.empty()) {
        std::istringstream mini(MINI_MAP);
        std::string error;
        if (!navigator.build(mini, error)) {
            std::cerr << "内置演示地图错误: " << error << "\n";
            return 1;
        }
        navigator.run_demo();
        if (!demo && !query_path.empty()) {
            std::ifstream file(query_path.c_str());
            if (!file) {
                std::cerr << "无法打开查询文件: " << query_path << "\n";
                return 1;
            }
            return run_queries(file, navigator, false);
        }
        if (!demo && interactive) {
            std::cout << "\n进入交互模式，输入 help 查看命令，输入 quit 退出。\n";
            return run_queries(std::cin, navigator, true);
        }
        return 0;
    }

    std::ifstream map_file;
    std::istream* map_stream = 0;
    std::string error;
    if (!read_map(map_path, map_stream, map_file, error)) {
        std::cerr << "错误: " << error << "\n";
        return 1;
    }
    if (!navigator.build(*map_stream, error)) {
        std::cerr << "错误: " << error << "\n";
        return 1;
    }

    if (demo) {
        navigator.run_demo();
        return 0;
    }
    if (!query_path.empty()) {
        if (query_path == "-") {
            return run_queries(std::cin, navigator, false);
        }
        std::ifstream query_file(query_path.c_str());
        if (!query_file) {
            std::cerr << "无法打开查询文件: " << query_path << "\n";
            return 1;
        }
        return run_queries(query_file, navigator, false);
    }
    if (interactive) {
        std::cout << "输入 help 查看命令，输入 quit 退出。\n";
        return run_queries(std::cin, navigator, true);
    }
    std::cerr << "请指定 --demo、--queries 文件 或 --interactive。\n";
    return 1;
}
