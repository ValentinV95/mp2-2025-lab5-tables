#include "containers/vector.hpp"
#include "tables/itable.hpp"
#include "tables/rb_tree.hpp"
#include "tables/sorted_array.hpp"
#include "tables/unsorted_array.hpp"
#include "tables/hash_table.hpp"
#include <iostream>
#include <chrono>
#include <random>
#include <string>
#include <memory>
#include <utility>
#include <algorithm>
#include <format>

std::string gen_string(size_t length) {
    static const char chars[] =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, sizeof(chars) - 2);

    std::string res(length, 0);
    std::generate_n(res.begin(), length, [&]() { return chars[dis(gen)]; });
    return res;
}

class TableFormatter {
private:
    size_t column_width_;

    size_t calculate_width(const Vector<std::string>& headers,
        const Vector<Vector<std::string>>& data,
        size_t col_index) {
        size_t max_width = headers[col_index].length();
        for (const auto& row : data) {
            if (col_index < row.size()) {
                max_width = std::max(max_width, row[col_index].length());
            }
        }
        return max_width + 2;
    }

public:
    TableFormatter(size_t default_width = 15) : column_width_(default_width) {}

    void print_separator(size_t num_columns, const Vector<size_t>& widths) const {
        std::cout << "+";
        for (size_t i = 0; i < num_columns; ++i) {
            std::cout << std::string(widths[i], '-') << "+";
        }
        std::cout << "\n";
    }

    void print_row(const Vector<std::string>& row, const Vector<size_t>& widths) const {
        std::cout << "|";
        for (size_t i = 0; i < row.size(); ++i) {
            std::cout << std::format("{:^{}}", row[i], widths[i]) << "|";
        }
        std::cout << "\n";
    }

    void print_table(const Vector<std::string>& headers,
        const Vector<Vector<std::string>>& data) {
        if (headers.empty()) return;

        size_t num_columns = headers.size();
        Vector<size_t> column_widths(num_columns);

        for (size_t i = 0; i < num_columns; ++i) {
            column_widths[i] = calculate_width(headers, data, i);
        }

        print_separator(num_columns, column_widths);
        print_row(headers, column_widths);
        print_separator(num_columns, column_widths);

        for (const auto& row : data) {
            print_row(row, column_widths);
        }

        print_separator(num_columns, column_widths);
    }
};


class TableBenchmark {
private:
    Vector<std::unique_ptr<ITable<int, std::string>>>& tables_;
    std::mt19937_64 gen_;
    std::uniform_int_distribution<> key_dist_;

    Vector<std::pair<int, std::string>> generate_test_data(int n) {
        Vector<std::pair<int, std::string>> test_data;
        test_data.reserve(n);
        for (int i = 0; i < n; ++i) {
            test_data.emplace_back(key_dist_(gen_), gen_string(100));
        }
        return test_data;
    }

    void clear_all_tables() {
        for (auto& table : tables_) {
            table->clear();
        }
    }

public:
    TableBenchmark(Vector<std::unique_ptr<ITable<int, std::string>>>& tables)
        : tables_(tables), gen_(std::random_device{}()), key_dist_(0, 1'000'000) {
    }

    Vector<Vector<std::string>> benchmark_insert(const Vector<int>& ns) {
        Vector<Vector<std::string>> results;

        for (int n : ns) {
            Vector<std::string> row = { std::to_string(n) };
            auto test_data = generate_test_data(n);

            for (auto& table : tables_) {
                table->reset_op_count();

                auto start = std::chrono::high_resolution_clock::now();
                for (const auto& [key, value] : test_data) {
                    table->insert(key, value);
                }
                auto end = std::chrono::high_resolution_clock::now();

                size_t op_count = table->op_count();
                auto duration = std::chrono::duration<double>(end - start);

                std::string cell = std::format("{} ({}s)", op_count, duration.count());
                row.push_back(cell);
            }

            results.push_back(row);
            clear_all_tables();
        }

        return results;
    }

    Vector<Vector<std::string>> benchmark_find(const Vector<int>& ns,
        double find_ratio = 0.5) {
        Vector<Vector<std::string>> results;
        std::uniform_real_distribution<> ratio_dist(0.0, 1.0);

        for (int n : ns) {
            Vector<std::string> row = { std::to_string(n) };
            auto test_data = generate_test_data(n);

            for (auto& table : tables_) {
                table->clear();
                for (const auto& [key, value] : test_data) {
                    table->insert(key, value);
                }
            }

            for (auto& table : tables_) {
                table->reset_op_count();

                auto start = std::chrono::high_resolution_clock::now();

                for (const auto& [key, value] : test_data) {
                    if (ratio_dist(gen_) < find_ratio) {
                        table->find(key);
                    }
                    else {
                        table->find(key_dist_(gen_));
                    }
                }

                auto end = std::chrono::high_resolution_clock::now();

                size_t op_count = table->op_count();
                auto duration = std::chrono::duration<double>(end - start);

                std::string cell = std::format("{} ({}s)", op_count, duration.count());
                row.push_back(cell);
            }

            results.push_back(row);
        }

        return results;
    }

    Vector<Vector<std::string>> benchmark_remove(const Vector<int>& ns,
        double remove_ratio = 0.3) {
        Vector<Vector<std::string>> results;
        std::uniform_real_distribution<> ratio_dist(0.0, 1.0);

        for (int n : ns) {
            Vector<std::string> row = { std::to_string(n) };
            auto test_data = generate_test_data(n);

            for (auto& table : tables_) {
                table->clear();
                for (const auto& [key, value] : test_data) {
                    table->insert(key, value);
                }
            }

            for (auto& table : tables_) {
                table->reset_op_count();

                auto start = std::chrono::high_resolution_clock::now();

                for (const auto& [key, value] : test_data) {
                    if (ratio_dist(gen_) < remove_ratio) {
                        table->remove(key);
                    }
                }

                auto end = std::chrono::high_resolution_clock::now();

                size_t op_count = table->op_count();
                auto duration = std::chrono::duration<double>(end - start);

                std::string cell = std::format("{} ({}s)", op_count, duration.count());
                row.push_back(cell);
            }

            results.push_back(row);
        }

        return results;
    }
};

int main() {
    Vector<std::unique_ptr<ITable<int, std::string>>> tables;

    tables.push_back(std::make_unique<RBTreeTable<int, std::string>>());
    tables.push_back(std::make_unique<HashTable<int, std::string>>());
    tables.push_back(std::make_unique<SortedArrayTable<int, std::string>>());
    tables.push_back(std::make_unique<UnsortedArrayTable<int, std::string>>());

    Vector<int> test_sizes = { 100, 200, 400, 800, 1600, 3200 };

    TableFormatter formatter;
    TableBenchmark benchmark(tables);

    Vector<std::string> headers = { "N" };
    for (auto& table : tables) {
        headers.push_back(table->type_name());
    }

    std::cout << "\n========== INSERT OPERATIONS BENCHMARK ==========\n\n";
    auto insert_results = benchmark.benchmark_insert(test_sizes);
    formatter.print_table(headers, insert_results);

    std::cout << "\n\n========== FIND OPERATIONS BENCHMARK ==========\n\n";
    auto find_results = benchmark.benchmark_find(test_sizes, 0.7);
    formatter.print_table(headers, find_results);

    std::cout << "\n\n========== REMOVE OPERATIONS BENCHMARK ==========\n\n";
    auto remove_results = benchmark.benchmark_remove(test_sizes, 0.3);
    formatter.print_table(headers, remove_results);

    return 0;
}

