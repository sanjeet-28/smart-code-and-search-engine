#include <iostream>
#include <vector>
#include <string>
#include <cmath>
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

bool runSearchTests() {
    std::cout << " - Testing SearchEngine (Integration)..." << std::endl;

    InvertedIndex index;
    Trie trie;

    // 1. Parse and index all 4 test files
    std::vector<std::string> paths = {
        "./tests/data/test_cpp.cpp",
        "./tests/data/test_python.py",
        "./tests/data/test_java.java",
        "./tests/data/test_js.js"
    };

    for (const auto& path : paths) {
        ParsedDocument doc = CodeParser::parse(path);
        index.addDocument(doc);
        for (const auto& pair : doc.tokens) {
            trie.insert(pair.first);
        }
    }

    SearchEngine engine(index, trie);
    Ranker ranker;

    // 2. Test Keyword Search
    auto kwResults = engine.search("class", SearchType::KEYWORD, 10, ranker);
    // "class" appears in C++, Python, Java, JS
    ASSERT_TRUE(kwResults.size() >= 4, "Keyword search for 'class' failed to find all occurrences");

    // 3. Test Class Search
    auto classResults = engine.search("pyrunner", SearchType::CLASS, 5, ranker);
    ASSERT_TRUE(!classResults.empty(), "Class search for pyrunner failed");
    ASSERT_EQ(classResults[0].filePath, "./tests/data/test_python.py", "pyrunner should be in python file");

    // 4. Test Function Search
    auto funcResults = engine.search("render", SearchType::FUNCTION, 5, ranker);
    ASSERT_TRUE(!funcResults.empty(), "Function search for render failed");
    ASSERT_EQ(funcResults[0].filePath, "./tests/data/test_js.js", "render function should be in JS file");

    // 5. Test Variable Search
    auto varResults = engine.search("count", SearchType::VARIABLE, 5, ranker);
    ASSERT_TRUE(varResults.size() >= 2, "Variable count should appear in at least 2 files (C++ and JS)");

    // 6. Test Prefix Search
    auto prefResults = engine.search("execute", SearchType::PREFIX, 5, ranker);
    ASSERT_TRUE(!prefResults.empty(), "Prefix search for execute failed");
    ASSERT_EQ(prefResults[0].filePath, "./tests/data/test_python.py", "Prefix search failed to match execute_task");

    // 7. Test Exact Substring Search
    // Matches: "void runProcess() {" in test_cpp.cpp
    auto exactResults = engine.search("void runProcess()", SearchType::EXACT, 5, ranker);
    ASSERT_EQ(exactResults.size(), 1, "Exact search count mismatch");
    ASSERT_EQ(exactResults[0].filePath, "./tests/data/test_cpp.cpp", "Exact search failed to find matching file");
    ASSERT_EQ(exactResults[0].matchedLines.size(), 1, "Exact match should be on 1 line");
    ASSERT_EQ(exactResults[0].matchedLines[0], 3, "Exact match line number mismatch");

    // Exact search with no match
    auto exactNone = engine.search("nonexistent phrase xyz", SearchType::EXACT, 5, ranker);
    ASSERT_TRUE(exactNone.empty(), "Exact search found nonexistent phrase");

    // 8. Test Heap vs Full Sort Consistency
    // Search for "count" variables, retrieve Top-2
    auto heapTop2 = engine.search("count", SearchType::VARIABLE, 2, ranker);
    auto sortTop2 = engine.searchWithFullSort("count", SearchType::VARIABLE, 2, ranker);

    ASSERT_EQ(heapTop2.size(), sortTop2.size(), "Top-K results size mismatch between heap and full sort");
    for (size_t i = 0; i < heapTop2.size(); ++i) {
        ASSERT_EQ(heapTop2[i].filePath, sortTop2[i].filePath, "File path mismatch at index");
        ASSERT_TRUE(std::abs(heapTop2[i].score - sortTop2[i].score) < 1e-5f, "Score mismatch at index");
    }

    return true;
}
