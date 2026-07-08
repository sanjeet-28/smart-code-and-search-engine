#ifndef KMP_SEARCH_H
#define KMP_SEARCH_H

#include <string>
#include <vector>

namespace KmpSearch {

// Computes the Longest Prefix Suffix (LPS) table for KMP.
// lps[i] stores the length of the longest proper prefix of pattern[0..i] which is also a suffix of pattern[0..i].
std::vector<int> computeLpsTable(const std::string& pattern);

// Performs KMP search. Returns a vector of starting indices where pattern matches text.
std::vector<size_t> searchKmp(const std::string& text, const std::string& pattern);

// Performs Naive Substring search for benchmarking purposes.
// Returns a vector of starting indices where pattern matches text.
std::vector<size_t> searchNaive(const std::string& text, const std::string& pattern);

} // namespace KmpSearch

#endif // KMP_SEARCH_H
