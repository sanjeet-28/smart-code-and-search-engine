#include "index/Trie.h"
#include "utils/StringUtils.h"
#include <algorithm>

Trie::Trie() : root(std::make_unique<TrieNode>()) {}

void Trie::insert(const std::string& word) {
    if (word.empty()) return;
    std::string lowerWord = StringUtils::toLowerCopy(word);

    TrieNode* curr = root.get();
    for (char c : lowerWord) {
        if (curr->children.find(c) == curr->children.end()) {
            curr->children[c] = std::make_unique<TrieNode>();
        }
        curr = curr->children[c].get();
    }
    curr->isEndOfWord = true;
    curr->word = lowerWord;
}

bool Trie::search(const std::string& word) const {
    if (word.empty()) return false;
    std::string lowerWord = StringUtils::toLowerCopy(word);

    const TrieNode* curr = root.get();
    for (char c : lowerWord) {
        auto it = curr->children.find(c);
        if (it == curr->children.end()) {
            return false;
        }
        curr = it->second.get();
    }
    return curr->isEndOfWord;
}

bool Trie::searchPrefix(const std::string& prefix) const {
    if (prefix.empty()) return false;
    std::string lowerPrefix = StringUtils::toLowerCopy(prefix);

    const TrieNode* curr = root.get();
    for (char c : lowerPrefix) {
        auto it = curr->children.find(c);
        if (it == curr->children.end()) {
            return false;
        }
        curr = it->second.get();
    }
    return true;
}

std::vector<std::string> Trie::getAutocomplete(const std::string& prefix, size_t limit) const {
    std::vector<std::string> results;
    if (prefix.empty()) return results;
    std::string lowerPrefix = StringUtils::toLowerCopy(prefix);

    const TrieNode* curr = root.get();
    for (char c : lowerPrefix) {
        auto it = curr->children.find(c);
        if (it == curr->children.end()) {
            return results;
        }
        curr = it->second.get();
    }

    collectWords(curr, results, limit);
    return results;
}

void Trie::collectWords(const TrieNode* node, std::vector<std::string>& results, size_t limit) const {
    if (results.size() >= limit) return;
    if (node->isEndOfWord) {
        results.push_back(node->word);
    }

    // Sort keys to guarantee deterministic alphabetical autocomplete suggestions
    std::vector<char> sortedKeys;
    for (const auto& pair : node->children) {
        sortedKeys.push_back(pair.first);
    }
    std::sort(sortedKeys.begin(), sortedKeys.end());

    for (char c : sortedKeys) {
        collectWords(node->children.at(c).get(), results, limit);
        if (results.size() >= limit) break;
    }
}

void Trie::clear() {
    root = std::make_unique<TrieNode>();
}
