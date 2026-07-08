#include <iostream>
#include <vector>
#include <string>
#include "index/InvertedIndex.h"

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

bool runIndexTests() {
    std::cout << " - Testing InvertedIndex..." << std::endl;
    InvertedIndex index;

    // 1. Create document 1 (C++ mock)
    ParsedDocument doc1;
    doc1.filePath = "src/vector.cpp";
    doc1.language = "cpp";
    doc1.totalTokens = 3;
    
    TokenOccurrence occClass;
    occClass.filePath = doc1.filePath;
    occClass.frequency = 1;
    occClass.lineNumbers = {1};
    occClass.roles = ROLE_KEYWORD;
    doc1.tokens["class"] = occClass;

    TokenOccurrence occVec;
    occVec.filePath = doc1.filePath;
    occVec.frequency = 1;
    occVec.lineNumbers = {1};
    occVec.roles = ROLE_CLASS;
    doc1.tokens["vector3"] = occVec;

    TokenOccurrence occNorm;
    occNorm.filePath = doc1.filePath;
    occNorm.frequency = 1;
    occNorm.lineNumbers = {3};
    occNorm.roles = ROLE_FUNCTION;
    doc1.tokens["normalize"] = occNorm;

    // 2. Create document 2 (Python mock)
    ParsedDocument doc2;
    doc2.filePath = "scripts/math_utils.py";
    doc2.language = "python";
    doc2.totalTokens = 4;

    TokenOccurrence occDef;
    occDef.filePath = doc2.filePath;
    occDef.frequency = 1;
    occDef.lineNumbers = {1};
    occDef.roles = ROLE_KEYWORD;
    doc2.tokens["def"] = occDef;

    TokenOccurrence occNorm2;
    occNorm2.filePath = doc2.filePath;
    occNorm2.frequency = 2; // Twice in this file
    occNorm2.lineNumbers = {1, 5};
    occNorm2.roles = ROLE_FUNCTION;
    doc2.tokens["normalize"] = occNorm2;

    TokenOccurrence occScale;
    occScale.filePath = doc2.filePath;
    occScale.frequency = 1;
    occScale.lineNumbers = {2};
    occScale.roles = ROLE_VARIABLE;
    doc2.tokens["scale"] = occScale;

    // 3. Register documents
    index.addDocument(doc1);
    index.addDocument(doc2);

    // 4. Assertions
    ASSERT_EQ(index.getDocumentCount(), 2, "Document count mismatch");
    ASSERT_EQ(index.getUniqueTokenCount(), 5, "Unique tokens count mismatch");

    // Lookups
    auto normList = index.lookup("normalize");
    ASSERT_EQ(normList.size(), 2, "normalize should appear in 2 files");
    
    // Check that we retrieved correct frequencies
    bool foundCpp = false;
    bool foundPy = false;
    for (const auto& occ : normList) {
        if (occ.filePath == "src/vector.cpp") {
            ASSERT_EQ(occ.frequency, 1, "normalize freq mismatch in vector.cpp");
            ASSERT_TRUE(occ.roles & ROLE_FUNCTION, "normalize in C++ should have ROLE_FUNCTION");
            foundCpp = true;
        } else if (occ.filePath == "scripts/math_utils.py") {
            ASSERT_EQ(occ.frequency, 2, "normalize freq mismatch in math_utils.py");
            ASSERT_TRUE(occ.roles & ROLE_FUNCTION, "normalize in Py should have ROLE_FUNCTION");
            foundPy = true;
        }
    }
    ASSERT_TRUE(foundCpp && foundPy, "Posting list should contain both files");

    auto scaleList = index.lookup("scale");
    ASSERT_EQ(scaleList.size(), 1, "scale should appear in 1 file");
    ASSERT_EQ(scaleList[0].filePath, "scripts/math_utils.py", "scale should be in python file");
    ASSERT_TRUE(scaleList[0].roles & ROLE_VARIABLE, "scale should be ROLE_VARIABLE");

    auto classList = index.lookup("class");
    ASSERT_EQ(classList.size(), 1, "class keyword should be in 1 file");
    ASSERT_TRUE(classList[0].roles & ROLE_KEYWORD, "class should have ROLE_KEYWORD");

    // Test case insensitivity lookup
    auto normUpper = index.lookup("NoRmAlIzE");
    ASSERT_EQ(normUpper.size(), 2, "Case-insensitive lookup failed for normalize");

    // Empty list for nonexistent tokens
    auto none = index.lookup("nonexistent");
    ASSERT_TRUE(none.empty(), "nonexistent token should return empty list");

    // Prevent duplicates
    index.addDocument(doc1);
    ASSERT_EQ(index.getDocumentCount(), 2, "Duplicate indexing guard failed");

    return true;
}
