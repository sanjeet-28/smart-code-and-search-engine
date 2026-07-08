#include <iostream>
#include <vector>
#include <string>
#include "history/SearchHistory.h"
#include "parser/CodeParser.h"
#include "index/InvertedIndex.h"
#include "index/Trie.h"
#include "search/SearchEngine.h"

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

bool testSearchHistoryOnly() {
    std::cout << " - Testing SearchHistory..." << std::endl;
    SearchHistory history(3); // Cap at 3 recent queries

    history.addQuery("dfs");
    history.addQuery("bfs");
    history.addQuery("dp");
    history.addQuery("dfs"); // duplicate query: updates recency to front and increases frequency count

    // Recent list should be {"dfs", "dp", "bfs"}
    auto recents = history.getRecentSearches();
    ASSERT_EQ(recents.size(), 3, "Recent queries size mismatch");
    ASSERT_EQ(recents[0], "dfs", "Recent[0] mismatch (should be dfs)");
    ASSERT_EQ(recents[1], "dp", "Recent[1] mismatch (should be dp)");
    ASSERT_EQ(recents[2], "bfs", "Recent[2] mismatch (should be bfs)");

    // Frequent list: dfs (2), bfs (1), dp (1)
    // Ordered: dfs (2), bfs (1 - alphabetical), dp (1 - alphabetical)
    auto frequents = history.getFrequentSearches(3);
    ASSERT_EQ(frequents.size(), 3, "Frequent queries size mismatch");
    
    ASSERT_EQ(frequents[0].first, "dfs", "Freq[0] name mismatch");
    ASSERT_EQ(frequents[0].second, 2, "Freq[0] count mismatch");
    
    ASSERT_EQ(frequents[1].first, "bfs", "Freq[1] name mismatch");
    ASSERT_EQ(frequents[1].second, 1, "Freq[1] count mismatch");
    
    ASSERT_EQ(frequents[2].first, "dp", "Freq[2] name mismatch");
    ASSERT_EQ(frequents[2].second, 1, "Freq[2] count mismatch");

    history.clear();
    ASSERT_TRUE(history.getRecentSearches().empty(), "Recent searches should be empty after clear");
    return true;
}

bool testSpellingSuggestions() {
    std::cout << " - Testing Spelling Suggestions (EditDistance integration)..." << std::endl;
    InvertedIndex index;
    Trie trie;

    // Index some mock tokens
    ParsedDocument doc;
    doc.filePath = "mock.cpp";
    doc.language = "cpp";
    
    TokenOccurrence occ;
    occ.filePath = doc.filePath;
    occ.frequency = 1;
    occ.lineNumbers = {1};

    doc.tokens["vector"] = occ;
    doc.tokens["matrix"] = occ;
    doc.tokens["binary"] = occ;
    doc.tokens["search"] = occ;

    index.addDocument(doc);
    for (const auto& pair : doc.tokens) {
        trie.insert(pair.first);
    }

    SearchEngine engine(index, trie);

    // Test suggestions
    auto sug1 = engine.suggestCorrections("vectur"); // distance 1 to "vector"
    ASSERT_EQ(sug1.size(), 1, "Spelling suggestions size mismatch for 'vectur'");
    ASSERT_EQ(sug1[0], "vector", "Spell suggestion failed for 'vectur'");

    auto sug2 = engine.suggestCorrections("serch"); // distance 1 to "search"
    ASSERT_EQ(sug2.size(), 1, "Spelling suggestions size mismatch for 'serch'");
    ASSERT_EQ(sug2[0], "search", "Spell suggestion failed for 'serch'");

    auto sug3 = engine.suggestCorrections("matrx"); // distance 1 to "matrix"
    ASSERT_EQ(sug3.size(), 1, "Spelling suggestions size mismatch for 'matrx'");
    ASSERT_EQ(sug3[0], "matrix", "Spell suggestion failed for 'matrx'");

    auto sugNone = engine.suggestCorrections("unrelated_garbage_token");
    ASSERT_TRUE(sugNone.empty(), "Should return no suggestions for unrelated token");

    return true;
}

bool runHistoryTests() {
    return testSearchHistoryOnly() && testSpellingSuggestions();
}
