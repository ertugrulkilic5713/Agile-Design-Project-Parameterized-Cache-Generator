#pragma once
#include <string>
#include <vector>

static std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos)
        return "";

    const auto last = value.find_last_not_of(" \t\r\n");

    return value.substr(first, last - first + 1);
}

static std::vector<std::string> split_csv_line(
    const std::string& line
) {
    std::vector<std::string> result;
    std::stringstream stream(line);
    std::string cell;

    while (std::getline(stream, cell, ',')) {
        result.push_back(trim(cell));
    }

    return result;
}
