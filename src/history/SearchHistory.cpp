#include "history/SearchHistory.h"
#include <algorithm>

SearchHistory::SearchHistory(size_t maxRecent) : maxRecentQueries(maxRecent) {}

void SearchHistory::addQuery(const std::string& query) {
    if (query.empty()) return;

    // 1. Update frequency map
    frequencyMap[query]++;

    // 2. Update recent queries list (move to front if exists to show recency)
    auto it = std::find(recentQueries.begin(), recentQueries.end(), query);
    if (it != recentQueries.end()) {
        recentQueries.erase(it);
    }

    recentQueries.insert(recentQueries.begin(), query);

    if (recentQueries.size() > maxRecentQueries) {
        recentQueries.pop_back();
    }
}

std::vector<std::string> SearchHistory::getRecentSearches() const {
    return recentQueries;
}

std::vector<std::pair<std::string, uint32_t>> SearchHistory::getFrequentSearches(size_t limit) const {
    std::vector<std::pair<std::string, uint32_t>> freqList(frequencyMap.begin(), frequencyMap.end());

    std::sort(freqList.begin(), freqList.end(), [](const auto& a, const auto& b) {
        if (a.second == b.second) {
            return a.first < b.first; // alphabetical tie-breaker
        }
        return a.second > b.second; // descending frequency order
    });

    if (freqList.size() > limit) {
        freqList.resize(limit);
    }
    return freqList;
}

void SearchHistory::clear() {
    recentQueries.clear();
    frequencyMap.clear();
}
