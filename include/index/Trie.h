#ifndef TRIE_H
#define TRIE_H

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

class TrieNode {
public:
    std::unordered_map<char, std::unique_ptr<TrieNode>> children;
    bool isEndOfWord = false;
    std::string word; // Stores the full word at the terminal node for fast access
};

class Trie {
public:
    Trie();
    ~Trie() = default;

    // Inserts a token into the Trie (case-insensitive).
    void insert(const std::string& word);

    // Searches for an exact token.
    bool search(const std::string& word) const;

    // Returns true if there is any token that has the given prefix.
    bool searchPrefix(const std::string& prefix) const;

    // Returns autocomplete suggestions for the given prefix up to the limit.
    std::vector<std::string> getAutocomplete(const std::string& prefix, size_t limit = 10) const;

    // Clears the entire Trie structure.
    void clear();

private:
    std::unique_ptr<TrieNode> root;

    // Recursive helper to traverse the sub-trie and collect words.
    void collectWords(const TrieNode* node, std::vector<std::string>& results, size_t limit) const;
};

#endif // TRIE_H
