#include "utils/EditDistance.h"
#include <vector>
#include <algorithm>

namespace EditDistance {

size_t calculate(const std::string& s1, const std::string& s2) {
    const std::string* str1 = &s1;
    const std::string* str2 = &s2;
    if (str1->length() > str2->length()) {
        std::swap(str1, str2);
    }

    size_t len1 = str1->length();
    size_t len2 = str2->length();

    if (len1 == 0) {
        return len2;
    }

    std::vector<size_t> prev(len1 + 1);
    std::vector<size_t> curr(len1 + 1);

    for (size_t i = 0; i <= len1; ++i) {
        prev[i] = i;
    }

    for (size_t j = 1; j <= len2; ++j) {
        curr[0] = j;
        for (size_t i = 1; i <= len1; ++i) {
            if ((*str1)[i - 1] == (*str2)[j - 1]) {
                curr[i] = prev[i - 1];
            } else {
                curr[i] = 1 + std::min({
                    prev[i],      // deletion
                    curr[i - 1],  // insertion
                    prev[i - 1]   // substitution
                });
            }
        }
        prev = curr;
    }

    return prev[len1];
}

} // namespace EditDistance
