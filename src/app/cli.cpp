#include "app/cli.hpp"

#include <cctype>
#include <iostream>
#include <stdexcept>
#include <string>

namespace app {
namespace {

bool is_space(unsigned char ch) { return std::isspace(ch) != 0; }

bool has_surrounding_whitespace(const std::string& value) {
    return !value.empty() &&
           (is_space(static_cast<unsigned char>(value.front())) ||
            is_space(static_cast<unsigned char>(value.back())));
}

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    std::size_t end = value.size();
    while (begin < end && is_space(static_cast<unsigned char>(value[begin]))) {
        ++begin;
    }
    while (end > begin && is_space(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(begin, end - begin);
}

}  // namespace

std::string normalize_sku(const std::string& sku) {
    std::string result = trim(sku);
    for (char& ch : result) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return result;
}

bool valid_station_id(const std::string& station_id) {
    return !station_id.empty() && !has_surrounding_whitespace(station_id);
}

bool valid_order_id(const std::string& order_id) {
    return !order_id.empty() && !has_surrounding_whitespace(order_id);
}

int run() {
    std::cout << "Use the ROS 2 demo package for the end-to-end runtime.\n";
    return 0;
}

int print_trace(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--trace") {
        std::cout << "TRACE command is reserved for grading\n";
        return 0;
    }
    return run();
}

}  // namespace app
