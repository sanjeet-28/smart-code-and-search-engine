#ifndef SEARCH_HISTORY_H
#define SEARCH_HISTORY_H

#include <string>
#include <vector>
#include <unordered_map>

class SearchHistory {
public:
    SearchHistory(size_t maxRecent = 10);

    // Log a new query, updating recent queue and frequency counts.
    void addQuery(const std::string& query);

    // Get recent queries, with the most recent first.
    std::vector<std::string> getRecentSearches() const;

    // Get the most frequent queries sorted by frequency descending.
    std::vector<std::pair<std::string, uint32_t>> getFrequentSearches(size_t limit = 5) const;

    // Clears the history log.
    void clear();

private:
    size_t maxRecentQueries;
    std::vector<std::string> recentQueries;
    std::unordered_map<std::string, uint32_t> frequencyMap;
};

#endif // SEARCH_HISTORY_H
