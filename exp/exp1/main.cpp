#ifndef _WIN32
#include <unistd.h>
#else
#include <io.h>
#include <windows.h>
#endif

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "../../mystl/stack.hpp"

struct EvalResult {
    bool ok;
    double value;
    std::string error;
    EvalResult() : ok(false), value(0.0), error() {}
};

class ExpressionCalculator {
public:
    EvalResult evaluate(const std::string& expression) {
        values_.clear();
        operators_.clear();
        EvalResult result;

        if (expression.empty()) {
            result.error = "空表达式";
            return result;
        }

        bool expect_operand = true;
        std::size_t i = 0;
        while (i < expression.size()) {
            char ch = expression[i];
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
                ++i;
                continue;
            }

            if (expect_operand) {
                if (std::isdigit(static_cast<unsigned char>(ch)) || ch == '.') {
                    std::size_t start = i;
                    bool has_digit = false;
                    bool has_dot = false;
                    while (i < expression.size()) {
                        char digit = expression[i];
                        if (std::isdigit(static_cast<unsigned char>(digit))) {
                            has_digit = true;
                            ++i;
                        } else if (digit == '.') {
                            if (has_dot) {
                                result.error = "数字格式错误：多余的小数点";
                                return result;
                            }
                            has_dot = true;
                            ++i;
                        } else {
                            break;
                        }
                    }
                    if (!has_digit) {
                        result.error = "数字格式错误：缺少数字";
                        return result;
                    }
                    std::string token = expression.substr(start, i - start);
                    double value = std::strtod(token.c_str(), 0);
                    values_.push(value);
                    expect_operand = false;
                    continue;
                }
                if (ch == '(') {
                    operators_.push(ch);
                    ++i;
                    continue;
                }
                if (ch == '+' || ch == '-') {
                    // 一元正负号：优先级高于乘除，且为右结合。
                    operators_.push(ch == '-' ? 'n' : 'p');
                    ++i;
                    continue;
                }
                if (ch == ')') {
                    result.error = "括号内缺少操作数";
                    return result;
                }
                result.error = std::string("非法字符或缺少操作数：") + ch;
                return result;
            }

            // 此时期望读到二元运算符或右括号。
            if (ch == ')') {
                bool found_left = false;
                while (!operators_.empty()) {
                    char op = operators_.top();
                    if (op == '(') {
                        operators_.pop();
                        found_left = true;
                        break;
                    }
                    operators_.pop();
                    if (!apply_operator(op, result)) {
                        return result;
                    }
                }
                if (!found_left) {
                    result.error = "括号不匹配：多余的右括号";
                    return result;
                }
                ++i;
                continue;
            }
            if (ch == '+' || ch == '-' || ch == '*' || ch == '/') {
                while (!operators_.empty() && operators_.top() != '(' &&
                       precedence(operators_.top()) >= precedence(ch)) {
                    char op = operators_.top();
                    operators_.pop();
                    if (!apply_operator(op, result)) {
                        return result;
                    }
                }
                operators_.push(ch);
                expect_operand = true;
                ++i;
                continue;
            }
            if (std::isdigit(static_cast<unsigned char>(ch)) || ch == '.' || ch == '(') {
                result.error = "缺少运算符";
                return result;
            }
            result.error = std::string("非法字符：") + ch;
            return result;
        }

        if (expect_operand) {
            if (!operators_.empty() && operators_.top() == '(') {
                result.error = "括号不匹配：缺少右括号";
            } else {
                result.error = "缺少操作数";
            }
            return result;
        }

        while (!operators_.empty()) {
            char op = operators_.top();
            operators_.pop();
            if (op == '(') {
                result.error = "括号不匹配：缺少右括号";
                return result;
            }
            if (!apply_operator(op, result)) {
                return result;
            }
        }
        if (values_.size() != 1) {
            result.error = "缺少操作数或运算符";
            return result;
        }
        result.value = values_.top();
        if (std::fabs(result.value) < 1e-12) {
            result.value = 0.0;
        }
        result.ok = true;
        return result;
    }

private:
    static int precedence(char op) {
        if (op == 'p' || op == 'n') {
            return 3;
        }
        if (op == '*' || op == '/') {
            return 2;
        }
        if (op == '+' || op == '-') {
            return 1;
        }
        return 0;
    }

    bool apply_operator(char op, EvalResult& result) {
        if (op == 'p' || op == 'n') {
            if (values_.empty()) {
                result.error = "缺少操作数";
                return false;
            }
            double value = values_.top();
            values_.pop();
            values_.push(op == 'n' ? -value : value);
            return true;
        }
        if (values_.size() < 2) {
            result.error = "缺少操作数";
            return false;
        }
        double right = values_.top();
        values_.pop();
        double left = values_.top();
        values_.pop();
        double answer = 0.0;
        if (op == '+') {
            answer = left + right;
        } else if (op == '-') {
            answer = left - right;
        } else if (op == '*') {
            answer = left * right;
        } else if (op == '/') {
            if (std::fabs(right) < 1e-12) {
                result.error = "除零错误：除数为零";
                return false;
            }
            answer = left / right;
        } else {
            result.error = "非法运算符";
            return false;
        }
        values_.push(answer);
        return true;
    }

    mystl::stack<double> values_;
    mystl::stack<char> operators_;
};

static bool stdin_is_terminal() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(fileno(stdin)) != 0;
#endif
}

static void print_result(const std::string& expression, const EvalResult& result, bool show_input) {
    if (show_input) {
        std::cout << "输入: " << expression << "\n";
    }
    if (result.ok) {
        std::cout << std::setprecision(12) << result.value << "\n";
    } else {
        std::cout << "错误: " << result.error << "\n";
    }
}

static void run_demo() {
    const char* cases[] = {
        "2 + 3 * (4 - 1)",
        "8 / 4 / 2",
        "10.5 + 0.5",
        "1 / (2 - 2)",
        "(1 + 2",
        "3 +",
        "2 + a",
        "2 * -(3 + 4)"
    };
    ExpressionCalculator calculator;
    std::cout << "=== 表达式计算器演示 ===\n";
    for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        EvalResult result = calculator.evaluate(cases[i]);
        print_result(cases[i], result, true);
    }
}

static int process_file(const std::string& path, ExpressionCalculator& calculator) {
    std::ifstream input(path.c_str());
    if (!input) {
        std::cerr << "无法打开文件: " << path << "\n";
        return 1;
    }
    std::string line;
    while (std::getline(input, line)) {
        EvalResult result = calculator.evaluate(line);
        print_result(line, result, false);
    }
    return 0;
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    ExpressionCalculator calculator;

    if (argc >= 2) {
        std::string option = argv[1];
        if (option == "--file" && argc >= 3) {
            return process_file(argv[2], calculator);
        }
        if (option == "--demo") {
            run_demo();
            return 0;
        }
        std::cerr << "用法: exp1 [--demo | --file 表达式文件]\n";
        return 1;
    }

    if (!stdin_is_terminal()) {
        std::string line;
        bool any_input = false;
        while (std::getline(std::cin, line)) {
            any_input = true;
            EvalResult result = calculator.evaluate(line);
            print_result(line, result, false);
        }
        if (!any_input) {
            run_demo();
        }
        return 0;
    }

    run_demo();
    std::cout << "\n进入交互模式，输入表达式后回车，输入空行或 EOF 退出。\n";
    while (true) {
        std::cout << "> ";
        std::cout.flush();
        std::string line;
        if (!std::getline(std::cin, line)) {
            break;
        }
        if (line.empty()) {
            break;
        }
        EvalResult result = calculator.evaluate(line);
        if (result.ok) {
            std::cout << std::setprecision(12) << result.value << "\n";
        } else {
            std::cout << "错误: " << result.error << "\n";
        }
    }
    return 0;
}
