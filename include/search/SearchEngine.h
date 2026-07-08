#ifndef SEARCH_ENGINE_H
#define SEARCH_ENGINE_H

#include "index/InvertedIndex.h"
#include "index/Trie.h"
#include "search/Ranker.h"
#include <string>
#include <vector>

enum class SearchType {
    KEYWORD,
    MULTI_KEYWORD,
    EXACT,
    PREFIX,
    FUNCTION,
    CLASS,
    VARIABLE
};

struct SearchResult {
    std::string filePath;
    float score = 0.0f;
    std::vector<uint32_t> matchedLines; // List of line numbers where query matched
};

class SearchEngine {
public:
    SearchEngine(const InvertedIndex& index, const Trie& trie);

    // Executes search and returns the top-K matches using a Min-Heap.
    std::vector<SearchResult> search(const std::string& query, 
                                     SearchType type, 
                                     size_t topK = 10,
                                     const Ranker& ranker = Ranker()) const;

    // Executes search and returns the top-K matches by sorting all results (for benchmarking comparison).
    std::vector<SearchResult> searchWithFullSort(const std::string& query, 
                                                 SearchType type, 
                                                 size_t topK = 10,
                                                 const Ranker& ranker = Ranker()) const;

    // Suggests alternate spelling recommendations using Edit Distance when query results are thin or empty.
    std::vector<std::string> suggestCorrections(const std::string& queryToken, size_t maxSuggestions = 3) const;

private:
    const InvertedIndex& index;
    const Trie& trie;

    // Internal implementations for each search strategy
    std::vector<SearchResult> executeKeyword(const std::string& token, uint8_t filterRole, const Ranker& ranker) const;
    std::vector<SearchResult> executeMultiKeyword(const std::string& query, const Ranker& ranker) const;
    std::vector<SearchResult> executePrefix(const std::string& prefix, const Ranker& ranker) const;
    std::vector<SearchResult> executeExact(const std::string& query, const Ranker& ranker) const;
};

#endif // SEARCH_ENGINE_H
