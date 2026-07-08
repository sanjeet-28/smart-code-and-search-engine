#ifndef EDIT_DISTANCE_H
#define EDIT_DISTANCE_H

#include <string>

namespace EditDistance {

// Computes the Levenshtein distance between two strings.
// Implements O(N * M) time and O(min(N, M)) space optimization.
size_t calculate(const std::string& s1, const std::string& s2);

} // namespace EditDistance

#endif // EDIT_DISTANCE_H
