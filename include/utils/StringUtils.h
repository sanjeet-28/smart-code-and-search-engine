#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <string>
#include <vector>

namespace StringUtils {

// Convert string to lowercase in-place
void toLower(std::string& str);

// Return a lowercase copy of the string
std::string toLowerCopy(const std::string& str);

// Trim whitespace from start and end of string in-place
void trim(std::string& str);

// Split a string by a delimiter
std::vector<std::string> split(const std::string& str, char delimiter);

// Tokenize a source code string into identifiers, variables, or words.
// Extracts contiguous alphanumeric characters + underscores.
std::vector<std::string> tokenizeCode(const std::string& code);

} // namespace StringUtils

#endif // STRING_UTILS_H
