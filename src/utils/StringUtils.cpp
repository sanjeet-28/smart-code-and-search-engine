#include "utils/StringUtils.h"
#include <algorithm>
#include <cctype>

namespace StringUtils {

void toLower(std::string& str) {
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
}

std::string toLowerCopy(const std::string& str) {
    std::string copy = str;
    toLower(copy);
    return copy;
}

void trim(std::string& str) {
    if (str.empty()) return;
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        str.clear();
        return;
    }
    size_t last = str.find_last_not_of(" \t\r\n");
    str = str.substr(first, (last - first + 1));
}

std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    size_t start = 0;
    size_t end = str.find(delimiter);
    while (end != std::string::npos) {
        tokens.push_back(str.substr(start, end - start));
        start = end + 1;
        end = str.find(delimiter, start);
    }
    tokens.push_back(str.substr(start));
    return tokens;
}

std::vector<std::string> tokenizeCode(const std::string& code) {
    std::vector<std::string> tokens;
    std::string currentToken;
    for (char c : code) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
            currentToken += c;
        } else {
            if (!currentToken.empty()) {
                tokens.push_back(currentToken);
                currentToken.clear();
            }
        }
    }
    if (!currentToken.empty()) {
        tokens.push_back(currentToken);
    }
    return tokens;
}

} // namespace StringUtils
