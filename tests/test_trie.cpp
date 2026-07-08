#include <iostream>
#include <vector>
#include <string>
#include "index/Trie.h"

#define ASSERT_TRUE(expr, msg) \
    if (!(expr)) { \
        std::cerr << "   [FAIL] Assertion failed: " << #expr << " | " << msg \
                  << " at " << __FILE__ << ":" << __LINE__ << std::endl; \
        return false; \
    }

#define ASSERT_EQ(val1, val2, msg) \
    if ((val1) != (val2)) { \
        std::cerr << "   [FAIL] Assertion failed: " << #val1 << " == " << #val2 \
                  << " (Actual: " << (val1) << " vs Expected: " << (val2) << ") | " << msg \
                  << " at " << __FILE__ << ":" << __LINE__ << std::endl; \
        return false; \
    }

bool runTrieTests() {
    std::cout << " - Testing Trie..." << std::endl;
    Trie trie;

    // 1. Insert elements
    trie.insert("apple");
    trie.insert("app");
    trie.insert("apricot");
    trie.insert("application");
    trie.insert("banana");

    // 2. Search exact match
    ASSERT_TRUE(trie.search("apple"), "apple should be found");
    ASSERT_TRUE(trie.search("app"), "app should be found");
    ASSERT_TRUE(trie.search("apricot"), "apricot should be found");
    ASSERT_TRUE(trie.search("banana"), "banana should be found");
    ASSERT_TRUE(!trie.search("appl"), "appl should not be found");
    ASSERT_TRUE(!trie.search("bananas"), "bananas should not be found");

    // Case insensitivity
    ASSERT_TRUE(trie.search("aPpLe"), "Case-insensitive exact search failed");

    // 3. Search prefix
    ASSERT_TRUE(trie.searchPrefix("appl"), "appl should be a valid prefix");
    ASSERT_TRUE(trie.searchPrefix("ap"), "ap should be a valid prefix");
    ASSERT_TRUE(trie.searchPrefix("ban"), "ban should be a valid prefix");
    ASSERT_TRUE(!trie.searchPrefix("cat"), "cat should not be a valid prefix");

    // 4. Autocomplete
    auto suggestions = trie.getAutocomplete("ap");
    // Sorted order: "app", "apple", "application", "apricot"
    ASSERT_EQ(suggestions.size(), 4, "Autocomplete suggestions count mismatch");
    ASSERT_EQ(suggestions[0], "app", "Suggestion 0 mismatch");
    ASSERT_EQ(suggestions[1], "apple", "Suggestion 1 mismatch");
    ASSERT_EQ(suggestions[2], "application", "Suggestion 2 mismatch");
    ASSERT_EQ(suggestions[3], "apricot", "Suggestion 3 mismatch");

    // Limit check
    auto suggestionsLimit = trie.getAutocomplete("ap", 2);
    ASSERT_EQ(suggestionsLimit.size(), 2, "Autocomplete suggestions limit failed");
    ASSERT_EQ(suggestionsLimit[0], "app", "Suggestion 0 mismatch");
    ASSERT_EQ(suggestionsLimit[1], "apple", "Suggestion 1 mismatch");

    // Nonexistent prefix suggestion
    auto suggestionsNone = trie.getAutocomplete("xyz");
    ASSERT_TRUE(suggestionsNone.empty(), "Nonexistent prefix should return empty suggestions");

    return true;
}
