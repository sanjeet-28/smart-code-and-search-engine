#include <iostream>
#include <vector>
#include <string>
#include <cassert>
#include "utils/StringUtils.h"
#include "utils/FileSystem.h"
#include "utils/KmpSearch.h"
#include "utils/EditDistance.h"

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

bool testStringUtils() {
    std::cout << " - Testing StringUtils..." << std::endl;

    // 1. toLower
    std::string str1 = "HELLO World 123!";
    StringUtils::toLower(str1);
    ASSERT_EQ(str1, "hello world 123!", "toLower failed");

    ASSERT_EQ(StringUtils::toLowerCopy("MixED Case"), "mixed case", "toLowerCopy failed");

    // 2. trim
    std::string str2 = "  \t hello \r\n ";
    StringUtils::trim(str2);
    ASSERT_EQ(str2, "hello", "trim failed");

    std::string strEmpty = "   ";
    StringUtils::trim(strEmpty);
    ASSERT_EQ(strEmpty, "", "trim empty failed");

    // 3. split
    std::vector<std::string> parts = StringUtils::split("cpp,py,java,js", ',');
    ASSERT_EQ(parts.size(), 4, "split size mismatch");
    ASSERT_EQ(parts[0], "cpp", "split element 0 mismatch");
    ASSERT_EQ(parts[1], "py", "split element 1 mismatch");
    ASSERT_EQ(parts[2], "java", "split element 2 mismatch");
    ASSERT_EQ(parts[3], "js", "split element 3 mismatch");

    // 4. tokenizeCode
    std::vector<std::string> tokens = StringUtils::tokenizeCode("int my_var1 = 100; // comment");
    // Should be {"int", "my_var1", "100", "comment"}
    ASSERT_EQ(tokens.size(), 4, "tokenizeCode size mismatch");
    ASSERT_EQ(tokens[0], "int", "tokenizeCode[0] mismatch");
    ASSERT_EQ(tokens[1], "my_var1", "tokenizeCode[1] mismatch");
    ASSERT_EQ(tokens[2], "100", "tokenizeCode[2] mismatch");
    ASSERT_EQ(tokens[3], "comment", "tokenizeCode[3] mismatch");

    return true;
}

bool testFileSystem() {
    std::cout << " - Testing FileSystem..." << std::endl;

    // 1. getExtension
    ASSERT_EQ(FileSystem::getExtension("main.cpp"), "cpp", "getExtension .cpp failed");
    ASSERT_EQ(FileSystem::getExtension("src/utils/file.py"), "py", "getExtension .py failed");
    ASSERT_EQ(FileSystem::getExtension("no_extension"), "", "getExtension no extension failed");
    ASSERT_EQ(FileSystem::getExtension("dot.dir/file_no_ext"), "", "getExtension path confusion failed");

    // 2. getFilesRecursive
    // We should be able to scan the current directory for ".h" or ".cpp" files
    std::vector<std::string> cppFiles = FileSystem::getFilesRecursive(".", {"cpp"});
    // We have test_runner.cpp, StringUtils.cpp, FileSystem.cpp, KmpSearch.cpp, EditDistance.cpp, etc.
    ASSERT_TRUE(!cppFiles.empty(), "getFilesRecursive should find at least one .cpp file");
    
    // Verify some files contain "StringUtils" in the path
    bool foundStrUtil = false;
    for (const auto& path : cppFiles) {
        if (path.find("StringUtils") != std::string::npos) {
            foundStrUtil = true;
            break;
        }
    }
    ASSERT_TRUE(foundStrUtil, "getFilesRecursive failed to list StringUtils.cpp");

    return true;
}

bool testKmpSearch() {
    std::cout << " - Testing KmpSearch..." << std::endl;

    // 1. computeLpsTable
    std::vector<int> lps = KmpSearch::computeLpsTable("AABAACAAB");
    std::vector<int> expectedLps = {0, 1, 0, 1, 2, 0, 1, 2, 3};
    ASSERT_EQ(lps.size(), expectedLps.size(), "LPS size mismatch");
    for (size_t i = 0; i < lps.size(); ++i) {
        ASSERT_EQ(lps[i], expectedLps[i], "LPS table mismatch at index");
    }

    // 2. searchKmp
    std::string text = "AABAACAADAABAA";
    std::string pattern = "AABA";
    std::vector<size_t> matches = KmpSearch::searchKmp(text, pattern);
    // Matches should be at index 0 and 9
    ASSERT_EQ(matches.size(), 2, "searchKmp match count mismatch");
    ASSERT_EQ(matches[0], 0, "searchKmp match index 0 mismatch");
    ASSERT_EQ(matches[1], 9, "searchKmp match index 1 mismatch");

    // 3. searchNaive comparison
    std::vector<size_t> naiveMatches = KmpSearch::searchNaive(text, pattern);
    ASSERT_EQ(matches.size(), naiveMatches.size(), "KMP vs Naive size mismatch");
    for (size_t i = 0; i < matches.size(); ++i) {
        ASSERT_EQ(matches[i], naiveMatches[i], "KMP vs Naive index mismatch");
    }

    // Test with edge cases
    ASSERT_TRUE(KmpSearch::searchKmp("abc", "").empty(), "Empty pattern should return no matches");
    ASSERT_TRUE(KmpSearch::searchKmp("abc", "abcdef").empty(), "Long pattern should return no matches");

    return true;
}

bool testEditDistance() {
    std::cout << " - Testing EditDistance..." << std::endl;

    // 1. Classic cases
    ASSERT_EQ(EditDistance::calculate("kitten", "sitting"), 3, "kitten sitting distance failed");
    ASSERT_EQ(EditDistance::calculate("flaw", "lawn"), 2, "flaw lawn distance failed");
    
    // 2. Edge cases (empty strings)
    ASSERT_EQ(EditDistance::calculate("", "abc"), 3, "empty vs abc failed");
    ASSERT_EQ(EditDistance::calculate("abc", ""), 3, "abc vs empty failed");
    ASSERT_EQ(EditDistance::calculate("", ""), 0, "empty vs empty failed");

    // 3. Identical strings
    ASSERT_EQ(EditDistance::calculate("compiler", "compiler"), 0, "identical strings failed");

    // 4. Case sensitivity
    ASSERT_EQ(EditDistance::calculate("Compiler", "compiler"), 1, "case sensitivity failed");

    return true;
}

bool runUtilsTests() {
    bool ok = true;
    ok = testStringUtils() && ok;
    ok = testFileSystem() && ok;
    ok = testKmpSearch() && ok;
    ok = testEditDistance() && ok;
    return ok;
}
