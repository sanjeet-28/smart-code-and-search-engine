#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <fstream>
#include <iomanip>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

#include "utils/FileSystem.h"
#include "utils/StringUtils.h"
#include "parser/CodeParser.h"
#include "index/InvertedIndex.h"
#include "index/Trie.h"
#include "search/SearchEngine.h"
#include "search/Ranker.h"
#include "history/SearchHistory.h"

// Retrieve process RAM usage in bytes
size_t getRamUsageBytes() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize;
    }
#endif
    return 0;
}

// Print code snippet for visual feedback
void printLineSnippet(const std::string& filePath, uint32_t lineNumber) {
    std::ifstream file(filePath);
    if (!file.is_open()) return;
    std::string line;
    uint32_t currentLine = 1;
    while (std::getline(file, line)) {
        if (currentLine == lineNumber) {
            StringUtils::trim(line);
            // Crop extremely long lines
            if (line.length() > 80) {
                line = line.substr(0, 77) + "...";
            }
            std::cout << "      [Line " << std::setw(3) << lineNumber << "]: " << line << std::endl;
            break;
        }
        currentLine++;
    }
}

int main() {
    std::cout << "==================================================" << std::endl;
    std::cout << "    SMART CODE SEARCH & SIMILARITY ENGINE CLI     " << std::endl;
    std::cout << "==================================================" << std::endl;

    std::string targetDir;
    std::vector<std::string> files;
    InvertedIndex index;
    Trie trie;
    SearchHistory history(10); // recent limit 10

    while (true) {
        std::cout << "\nEnter directory path to index: ";
        std::getline(std::cin, targetDir);
        StringUtils::trim(targetDir);
        if (targetDir.empty()) {
            std::cout << "Path cannot be empty. Please try again." << std::endl;
            continue;
        }

        std::cout << "Scanning directory recursively..." << std::endl;
        files = FileSystem::getFilesRecursive(targetDir, {"cpp", "cc", "h", "hpp", "py", "java", "js"});
        if (files.empty()) {
            std::cout << "[Error] No supported files found in: " << targetDir << std::endl;
            std::cout << "Supported extensions: .cpp, .cc, .h, .hpp, .py, .java, .js" << std::endl;
            continue;
        }
        break;
    }

    std::cout << "Found " << files.size() << " source files. Starting indexing..." << std::endl;

    size_t startRam = getRamUsageBytes();
    auto startBuild = std::chrono::high_resolution_clock::now();

    size_t totalTokens = 0;
    for (const auto& filePath : files) {
        ParsedDocument doc = CodeParser::parse(filePath);
        index.addDocument(doc);
        totalTokens += doc.totalTokens;
        for (const auto& pair : doc.tokens) {
            trie.insert(pair.first);
        }
    }

    auto endBuild = std::chrono::high_resolution_clock::now();
    double buildTimeMs = std::chrono::duration<double, std::milli>(endBuild - startBuild).count();
    size_t endRam = getRamUsageBytes();
    double memoryUsageMb = static_cast<double>(endRam - startRam) / (1024.0 * 1024.0);
    if (memoryUsageMb < 0) memoryUsageMb = 0.0;

    std::cout << "\nIndex Construction Complete!" << std::endl;
    std::cout << " - Files Indexed:       " << files.size() << std::endl;
    std::cout << " - Total Tokens Extracted: " << totalTokens << std::endl;
    std::cout << " - Unique Tokens Indexed:  " << index.getUniqueTokenCount() << std::endl;
    std::cout << " - Build Time:          " << std::fixed << std::setprecision(2) << buildTimeMs << " ms" << std::endl;
    std::cout << " - RAM Working Set WSS: " << std::fixed << std::setprecision(2) << memoryUsageMb << " MB" << std::endl;
    std::cout << "==================================================" << std::endl;

    SearchEngine searchEngine(index, trie);
    Ranker ranker;

    while (true) {
        std::cout << "\n--- MAIN MENU ---" << std::endl;
        std::cout << "1. Keyword Search" << std::endl;
        std::cout << "2. Class Search" << std::endl;
        std::cout << "3. Function Search" << std::endl;
        std::cout << "4. Variable Search" << std::endl;
        std::cout << "5. Multi-Keyword Search" << std::endl;
        std::cout << "6. Prefix Search" << std::endl;
        std::cout << "7. Exact Substring Search" << std::endl;
        std::cout << "8. Trie Autocomplete Suggestions" << std::endl;
        std::cout << "9. View Search History" << std::endl;
        std::cout << "0. Exit" << std::endl;
        std::cout << "Select option: ";

        std::string choiceStr;
        std::getline(std::cin, choiceStr);
        StringUtils::trim(choiceStr);
        if (choiceStr.empty()) continue;

        int choice = -1;
        try {
            choice = std::stoi(choiceStr);
        } catch (...) {
            std::cout << "Invalid selection. Please enter a number." << std::endl;
            continue;
        }

        if (choice == 0) {
            std::cout << "Exiting Smart Code Search Engine. Goodbye!" << std::endl;
            break;
        }

        if (choice < 1 || choice > 9) {
            std::cout << "Invalid choice. Please select from the menu." << std::endl;
            continue;
        }

        if (choice == 9) {
            std::cout << "\n--- SEARCH HISTORY STATISTICS ---" << std::endl;
            std::cout << "Recent Searches (newest first):" << std::endl;
            auto recents = history.getRecentSearches();
            if (recents.empty()) {
                std::cout << "  (none)" << std::endl;
            } else {
                for (const auto& q : recents) {
                    std::cout << "  - " << q << std::endl;
                }
            }

            std::cout << "\nMost Frequent Searches:" << std::endl;
            auto frequents = history.getFrequentSearches(5);
            if (frequents.empty()) {
                std::cout << "  (none)" << std::endl;
            } else {
                for (const auto& pair : frequents) {
                    std::cout << "  - " << pair.first << " (" << pair.second << " times)" << std::endl;
                }
            }
            continue;
        }

        std::cout << "Enter search query: ";
        std::string query;
        std::getline(std::cin, query);
        StringUtils::trim(query);
        if (query.empty()) {
            std::cout << "Query cannot be empty." << std::endl;
            continue;
        }

        // Add query to history
        history.addQuery(query);

        if (choice == 8) {
            // Trie Autocomplete
            auto suggestions = trie.getAutocomplete(query, 10);
            std::cout << "\nAutocomplete suggestions for prefix '" << query << "':" << std::endl;
            if (suggestions.empty()) {
                std::cout << "  No completions found." << std::endl;
            } else {
                for (size_t i = 0; i < suggestions.size(); ++i) {
                    std::cout << "  " << (i + 1) << ". " << suggestions[i] << std::endl;
                }
            }
            continue;
        }

        // Map choice to SearchType
        SearchType searchType;
        std::string typeLabel;
        if (choice == 1) { searchType = SearchType::KEYWORD; typeLabel = "Keyword Search"; }
        else if (choice == 2) { searchType = SearchType::CLASS; typeLabel = "Class Search"; }
        else if (choice == 3) { searchType = SearchType::FUNCTION; typeLabel = "Function Search"; }
        else if (choice == 4) { searchType = SearchType::VARIABLE; typeLabel = "Variable Search"; }
        else if (choice == 5) { searchType = SearchType::MULTI_KEYWORD; typeLabel = "Multi-Keyword Search"; }
        else if (choice == 6) { searchType = SearchType::PREFIX; typeLabel = "Prefix Search"; }
        else if (choice == 7) { searchType = SearchType::EXACT; typeLabel = "Exact Substring Search"; }

        std::cout << "\nExecuting " << typeLabel << " for: '" << query << "'..." << std::endl;

        auto startSearch = std::chrono::high_resolution_clock::now();
        auto results = searchEngine.search(query, searchType, 10, ranker);
        auto endSearch = std::chrono::high_resolution_clock::now();
        double searchTimeMs = std::chrono::duration<double, std::milli>(endSearch - startSearch).count();

        std::cout << "Search completed in " << std::fixed << std::setprecision(4) << searchTimeMs << " ms" << std::endl;

        if (results.empty()) {
            std::cout << "No matching documents found." << std::endl;
            
            // Check for spelling suggestions if it is a single-word keyword query
            if (choice == 1 && query.find(' ') == std::string::npos) {
                auto spellingSuggestions = searchEngine.suggestCorrections(query, 3);
                if (!spellingSuggestions.empty()) {
                    std::cout << "Did you mean: ";
                    for (size_t i = 0; i < spellingSuggestions.size(); ++i) {
                        std::cout << "'" << spellingSuggestions[i] << "'";
                        if (i + 1 < spellingSuggestions.size()) std::cout << " or ";
                    }
                    std::cout << "?" << std::endl;
                }
            }
        } else {
            std::cout << "\nTop-" << results.size() << " Ranked Matches:" << std::endl;
            for (size_t i = 0; i < results.size(); ++i) {
                const auto& res = results[i];
                std::cout << (i + 1) << ". [" << std::fixed << std::setprecision(2) << res.score << "] " << res.filePath << std::endl;
                std::cout << "   Occurrences on lines: ";
                for (size_t lineIdx = 0; lineIdx < std::min(res.matchedLines.size(), size_t(5)); ++lineIdx) {
                    std::cout << res.matchedLines[lineIdx];
                    if (lineIdx + 1 < std::min(res.matchedLines.size(), size_t(5))) std::cout << ", ";
                }
                if (res.matchedLines.size() > 5) {
                    std::cout << " (and " << (res.matchedLines.size() - 5) << " more)";
                }
                std::cout << std::endl;
                
                // Show snippets
                std::cout << "   Snippets:" << std::endl;
                for (size_t snippetIdx = 0; snippetIdx < std::min(res.matchedLines.size(), size_t(2)); ++snippetIdx) {
                    printLineSnippet(res.filePath, res.matchedLines[snippetIdx]);
                }
            }
        }
    }

    return 0;
}
