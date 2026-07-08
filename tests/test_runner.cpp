#include <iostream>

// Declarations of individual test suite runner functions
bool runUtilsTests();
bool runParserTests();
bool runIndexTests();
bool runTrieTests();
bool runSearchTests();
bool runHistoryTests();

int main() {
    int suitesRun = 0;
    int suitesPassed = 0;

    std::cout << "==================================================" << std::endl;
    std::cout << "      SMART CODE SEARCH ENGINE - TEST HARNESS     " << std::endl;
    std::cout << "==================================================" << std::endl;

    // Run Utils Suite
    suitesRun++;
    std::cout << "[ RUN ] runUtilsTests..." << std::endl;
    if (runUtilsTests()) {
        std::cout << "[ OK  ] runUtilsTests passed!" << std::endl;
        suitesPassed++;
    } else {
        std::cerr << "[FAIL ] runUtilsTests failed!" << std::endl;
    }

    // Run Parser Suite
    suitesRun++;
    std::cout << "[ RUN ] runParserTests..." << std::endl;
    if (runParserTests()) {
        std::cout << "[ OK  ] runParserTests passed!" << std::endl;
        suitesPassed++;
    } else {
        std::cerr << "[FAIL ] runParserTests failed!" << std::endl;
    }

    // Run Index Suite
    suitesRun++;
    std::cout << "[ RUN ] runIndexTests..." << std::endl;
    if (runIndexTests()) {
        std::cout << "[ OK  ] runIndexTests passed!" << std::endl;
        suitesPassed++;
    } else {
        std::cerr << "[FAIL ] runIndexTests failed!" << std::endl;
    }

    // Run Trie Suite
    suitesRun++;
    std::cout << "[ RUN ] runTrieTests..." << std::endl;
    if (runTrieTests()) {
        std::cout << "[ OK  ] runTrieTests passed!" << std::endl;
        suitesPassed++;
    } else {
        std::cerr << "[FAIL ] runTrieTests failed!" << std::endl;
    }

    // Run Search Suite
    suitesRun++;
    std::cout << "[ RUN ] runSearchTests..." << std::endl;
    if (runSearchTests()) {
        std::cout << "[ OK  ] runSearchTests passed!" << std::endl;
        suitesPassed++;
    } else {
        std::cerr << "[FAIL ] runSearchTests failed!" << std::endl;
    }

    // Run History Suite
    suitesRun++;
    std::cout << "[ RUN ] runHistoryTests..." << std::endl;
    if (runHistoryTests()) {
        std::cout << "[ OK  ] runHistoryTests passed!" << std::endl;
        suitesPassed++;
    } else {
        std::cerr << "[FAIL ] runHistoryTests failed!" << std::endl;
    }





    std::cout << "==================================================" << std::endl;
    std::cout << "Test Suite Results: " << suitesPassed << " / " << suitesRun << " suites passed." << std::endl;
    std::cout << "==================================================" << std::endl;

    return (suitesPassed == suitesRun) ? 0 : 1;
}
