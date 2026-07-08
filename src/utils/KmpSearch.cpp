#include "utils/KmpSearch.h"

namespace KmpSearch {

std::vector<int> computeLpsTable(const std::string& pattern) {
    int m = pattern.length();
    std::vector<int> lps(m, 0);
    if (m == 0) return lps;
    
    int len = 0;
    int i = 1;
    while (i < m) {
        if (pattern[i] == pattern[len]) {
            len++;
            lps[i] = len;
            i++;
        } else {
            if (len != 0) {
                len = lps[len - 1];
            } else {
                lps[i] = 0;
                i++;
            }
        }
    }
    return lps;
}

std::vector<size_t> searchKmp(const std::string& text, const std::string& pattern) {
    std::vector<size_t> indices;
    if (pattern.empty() || text.empty() || pattern.length() > text.length()) {
        return indices;
    }
    
    std::vector<int> lps = computeLpsTable(pattern);
    int n = text.length();
    int m = pattern.length();
    int i = 0; // index for text
    int j = 0; // index for pattern
    
    while (i < n) {
        if (pattern[j] == text[i]) {
            i++;
            j++;
        }
        if (j == m) {
            indices.push_back(i - j);
            j = lps[j - 1];
        } else if (i < n && pattern[j] != text[i]) {
            if (j != 0) {
                j = lps[j - 1];
            } else {
                i++;
            }
        }
    }
    return indices;
}

std::vector<size_t> searchNaive(const std::string& text, const std::string& pattern) {
    std::vector<size_t> indices;
    if (pattern.empty() || text.empty() || pattern.length() > text.length()) {
        return indices;
    }
    
    int n = text.length();
    int m = pattern.length();
    for (int i = 0; i <= n - m; ++i) {
        int j = 0;
        while (j < m && text[i + j] == pattern[j]) {
            j++;
        }
        if (j == m) {
            indices.push_back(i);
        }
    }
    return indices;
}

} // namespace KmpSearch
