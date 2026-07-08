#include "search/SearchEngine.h"
#include "utils/StringUtils.h"
#include "utils/KmpSearch.h"
#include "utils/FileSystem.h"
#include "utils/EditDistance.h"
#include <queue>
#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace {

// Comparator for the min-heap to keep the top-K elements
struct CompareResult {
    bool operator()(const SearchResult& a, const SearchResult& b) const {
        if (std::abs(a.score - b.score) < 1e-5f) {
            // Tie breaker: pop alphabetically larger files first so smaller ones remain in heap
            return a.filePath < b.filePath;
        }
        return a.score > b.score; // Min-heap pops smaller scores first
    }
};

// Sifts through all results to extract the top-K using a min-heap
std::vector<SearchResult> selectTopK(const std::vector<SearchResult>& allResults, size_t K) {
    if (K == 0 || allResults.empty()) return {};

    std::priority_queue<SearchResult, std::vector<SearchResult>, CompareResult> minHeap;
    for (const auto& res : allResults) {
        if (minHeap.size() < K) {
            minHeap.push(res);
        } else {
            // Check if current result is better than the worst in our top-K
            bool isBetter = false;
            if (res.score > minHeap.top().score) {
                isBetter = true;
            } else if (std::abs(res.score - minHeap.top().score) < 1e-5f && res.filePath < minHeap.top().filePath) {
                isBetter = true;
            }

            if (isBetter) {
                minHeap.pop();
                minHeap.push(res);
            }
        }
    }

    std::vector<SearchResult> topK;
    while (!minHeap.empty()) {
        topK.push_back(minHeap.top());
        minHeap.pop();
    }
    // Reverse to display highest scores first
    std::reverse(topK.begin(), topK.end());
    return topK;
}

// Switch-case dispatcher to run the appropriate search strategy
std::vector<SearchResult> runSearchStrategy(const SearchEngine* engine, 
                                            const std::string& query, 
                                            SearchType type, 
                                            const Ranker& ranker) {
    switch (type) {
        case SearchType::KEYWORD:
            return engine->search(query, SearchType::KEYWORD, 999999, ranker); 
        case SearchType::FUNCTION:
            return engine->search(query, SearchType::FUNCTION, 999999, ranker);
        case SearchType::CLASS:
            return engine->search(query, SearchType::CLASS, 999999, ranker);
        case SearchType::VARIABLE:
            return engine->search(query, SearchType::VARIABLE, 999999, ranker);
        case SearchType::MULTI_KEYWORD:
            return engine->search(query, SearchType::MULTI_KEYWORD, 999999, ranker);
        case SearchType::PREFIX:
            return engine->search(query, SearchType::PREFIX, 999999, ranker);
        case SearchType::EXACT:
            return engine->search(query, SearchType::EXACT, 999999, ranker);
    }
    return {};
}

} // namespace

SearchEngine::SearchEngine(const InvertedIndex& idx, const Trie& t)
    : index(idx), trie(t) {}

std::vector<SearchResult> SearchEngine::search(const std::string& query, 
                                               SearchType type, 
                                               size_t topK, 
                                               const Ranker& ranker) const {
    std::vector<SearchResult> allResults;
    if (query.empty()) return {};

    switch (type) {
        case SearchType::KEYWORD:
            allResults = executeKeyword(query, 0, ranker);
            break;
        case SearchType::FUNCTION:
            allResults = executeKeyword(query, ROLE_FUNCTION, ranker);
            break;
        case SearchType::CLASS:
            allResults = executeKeyword(query, ROLE_CLASS, ranker);
            break;
        case SearchType::VARIABLE:
            allResults = executeKeyword(query, ROLE_VARIABLE, ranker);
            break;
        case SearchType::MULTI_KEYWORD:
            allResults = executeMultiKeyword(query, ranker);
            break;
        case SearchType::PREFIX:
            allResults = executePrefix(query, ranker);
            break;
        case SearchType::EXACT:
            allResults = executeExact(query, ranker);
            break;
    }

    if (topK >= 999999) {
        return allResults;
    }

    return selectTopK(allResults, topK);
}

std::vector<SearchResult> SearchEngine::searchWithFullSort(const std::string& query, 
                                                           SearchType type, 
                                                           size_t topK, 
                                                           const Ranker& ranker) const {
    std::vector<SearchResult> allResults = runSearchStrategy(this, query, type, ranker);

    std::sort(allResults.begin(), allResults.end(), [](const SearchResult& a, const SearchResult& b) {
        if (std::abs(a.score - b.score) < 1e-5f) {
            return a.filePath < b.filePath;
        }
        return a.score > b.score;
    });

    if (allResults.size() > topK) {
        allResults.resize(topK);
    }
    return allResults;
}

std::vector<SearchResult> SearchEngine::executeKeyword(const std::string& token, 
                                                       uint8_t filterRole, 
                                                       const Ranker& ranker) const {
    std::vector<SearchResult> results;
    std::vector<TokenOccurrence> occurrences = index.lookup(token);

    for (const auto& occ : occurrences) {
        if (filterRole != 0 && !(occ.roles & filterRole)) {
            continue;
        }

        SearchResult res;
        res.filePath = occ.filePath;
        res.score = ranker.calculateScore(occ, token, token, filterRole);
        res.matchedLines = occ.lineNumbers;
        results.push_back(res);
    }
    return results;
}

std::vector<SearchResult> SearchEngine::executeMultiKeyword(const std::string& query, 
                                                           const Ranker& ranker) const {
    std::vector<std::string> queryTokens = StringUtils::tokenizeCode(query);
    if (queryTokens.empty()) return {};

    std::unordered_map<std::string, SearchResult> docMap;
    std::unordered_map<std::string, size_t> matchedTokensCount;

    for (const auto& qTok : queryTokens) {
        std::vector<TokenOccurrence> occurrences = index.lookup(qTok);
        for (const auto& occ : occurrences) {
            auto& res = docMap[occ.filePath];
            res.filePath = occ.filePath;
            res.score += ranker.calculateScore(occ, qTok, qTok, 0);

            // Merge line numbers, keeping them unique
            for (uint32_t line : occ.lineNumbers) {
                if (res.matchedLines.empty() || std::find(res.matchedLines.begin(), res.matchedLines.end(), line) == res.matchedLines.end()) {
                    res.matchedLines.push_back(line);
                }
            }
            matchedTokensCount[occ.filePath]++;
        }
    }

    std::vector<SearchResult> results;
    for (auto& pair : docMap) {
        SearchResult res = pair.second;
        std::sort(res.matchedLines.begin(), res.matchedLines.end());

        size_t matches = matchedTokensCount[res.filePath];
        float matchRatio = static_cast<float>(matches) / queryTokens.size();
        res.score *= (1.0f + matchRatio * 2.0f); // Multi-word match bonus (up to 3x)
        
        results.push_back(res);
    }

    return results;
}

std::vector<SearchResult> SearchEngine::executePrefix(const std::string& prefix, 
                                                      const Ranker& ranker) const {
    std::vector<std::string> completions = trie.getAutocomplete(prefix, 50);
    if (completions.empty()) return {};

    std::unordered_map<std::string, SearchResult> docMap;

    for (const auto& comp : completions) {
        std::vector<TokenOccurrence> occurrences = index.lookup(comp);
        for (const auto& occ : occurrences) {
            auto& res = docMap[occ.filePath];
            res.filePath = occ.filePath;
            res.score += ranker.calculateScore(occ, prefix, comp, 0);

            for (uint32_t line : occ.lineNumbers) {
                if (res.matchedLines.empty() || std::find(res.matchedLines.begin(), res.matchedLines.end(), line) == res.matchedLines.end()) {
                    res.matchedLines.push_back(line);
                }
            }
        }
    }

    std::vector<SearchResult> results;
    for (auto& pair : docMap) {
        std::sort(pair.second.matchedLines.begin(), pair.second.matchedLines.end());
        results.push_back(pair.second);
    }
    return results;
}

std::vector<SearchResult> SearchEngine::executeExact(const std::string& query, 
                                                     const Ranker& ranker) const {
    (void)ranker; // Silence unused parameter warning since exact matching uses dynamic offsets and high base scores
    std::vector<std::string> queryTokens = StringUtils::tokenizeCode(query);
    if (queryTokens.empty()) return {};

    // 1. Prune candidates: find files containing all terms
    std::unordered_set<std::string> candidateFiles;
    bool first = true;
    for (const auto& qTok : queryTokens) {
        std::vector<TokenOccurrence> occurrences = index.lookup(qTok);
        std::unordered_set<std::string> currentFiles;
        for (const auto& occ : occurrences) {
            currentFiles.insert(occ.filePath);
        }

        if (first) {
            candidateFiles = currentFiles;
            first = false;
        } else {
            std::unordered_set<std::string> intersection;
            for (const auto& f : candidateFiles) {
                if (currentFiles.count(f)) {
                    intersection.insert(f);
                }
            }
            candidateFiles = intersection;
        }

        if (candidateFiles.empty()) break;
    }

    std::vector<SearchResult> results;

    // 2. Perform exact substring match using KMP on pruned candidate files
    for (const auto& filePath : candidateFiles) {
        std::string content;
        if (FileSystem::readFileContent(filePath, content)) {
            std::string lowerContent = StringUtils::toLowerCopy(content);
            std::string lowerQuery = StringUtils::toLowerCopy(query);

            std::vector<size_t> byteOffsets = KmpSearch::searchKmp(lowerContent, lowerQuery);
            if (!byteOffsets.empty()) {
                SearchResult res;
                res.filePath = filePath;
                res.score = 150.0f + byteOffsets.size() * 10.0f; // High base score for exact matches

                // Map byte offsets to line numbers
                for (size_t offset : byteOffsets) {
                    uint32_t line = 1;
                    for (size_t idx = 0; idx < offset && idx < content.length(); ++idx) {
                        if (content[idx] == '\n') {
                            line++;
                        }
                    }
                    if (res.matchedLines.empty() || res.matchedLines.back() != line) {
                        res.matchedLines.push_back(line);
                    }
                }
                results.push_back(res);
            }
        }
    }

    return results;
}

std::vector<std::string> SearchEngine::suggestCorrections(const std::string& queryToken, size_t maxSuggestions) const {
    if (queryToken.empty()) return {};
    std::string lowerQuery = StringUtils::toLowerCopy(queryToken);

    std::vector<std::pair<std::string, size_t>> candidates;
    const auto& rawIndex = index.getRawIndex();

    for (const auto& pair : rawIndex) {
        const std::string& token = pair.first;

        // Length pruning: if length difference is > 2, Levenshtein distance must be > 2.
        int lenDiff = std::abs(static_cast<int>(token.length()) - static_cast<int>(lowerQuery.length()));
        if (lenDiff > 2) continue;

        size_t dist = EditDistance::calculate(lowerQuery, token);
        if (dist <= 2) {
            candidates.push_back({token, dist});
        }
    }

    // Sort by edit distance first, then alphabetically
    std::sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
        if (a.second == b.second) {
            return a.first < b.first;
        }
        return a.second < b.second;
    });

    std::vector<std::string> suggestions;
    for (size_t i = 0; i < maxSuggestions && i < candidates.size(); ++i) {
        suggestions.push_back(candidates[i].first);
    }
    return suggestions;
}
