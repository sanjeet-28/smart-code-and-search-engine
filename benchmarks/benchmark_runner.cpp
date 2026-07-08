#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <unordered_set>
#include <random>
#include <cmath>
#include <iomanip>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

#include "utils/FileSystem.h"
#include "utils/StringUtils.h"
#include "utils/KmpSearch.h"
#include "utils/EditDistance.h"
#include "parser/CodeParser.h"
#include "index/InvertedIndex.h"
#include "index/Trie.h"
#include "search/SearchEngine.h"
#include "search/Ranker.h"

// Retrieve process RAM usage in bytes
size_t getRamUsage() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize;
    }
#endif
    return 0;
}

// Linear Scan Baseline
std::vector<SearchResult> runLinearScan(const std::vector<ParsedDocument>& docs, const std::string& token) {
    std::vector<SearchResult> results;
    std::string lowerToken = StringUtils::toLowerCopy(token);
    for (const auto& doc : docs) {
        auto it = doc.tokens.find(lowerToken);
        if (it != doc.tokens.end()) {
            SearchResult res;
            res.filePath = doc.filePath;
            res.score = it->second.frequency;
            res.matchedLines = it->second.lineNumbers;
            results.push_back(res);
        }
    }
    return results;
}

// Prefix Scan Baseline
std::vector<std::string> runPrefixScan(const InvertedIndex& index, const std::string& prefix) {
    std::vector<std::string> matches;
    std::string lowerPrefix = StringUtils::toLowerCopy(prefix);
    const auto& rawIndex = index.getRawIndex();
    for (const auto& pair : rawIndex) {
        if (pair.first.rfind(lowerPrefix, 0) == 0) {
            matches.push_back(pair.first);
        }
    }
    return matches;
}

// Updates README.md between the benchmark markers
void updateReadme(const std::string& directoryPath, 
                  size_t filesCount, 
                  size_t uniqueTokens, 
                  size_t totalTokensCount,
                  double buildTimeMs,
                  double ramMb,
                  double indexLookupMs, double linearScanMs,
                  double triePrefixMs, double prefixScanMs,
                  double kmpMs, double naiveMs,
                  double heapMs, double sortMs,
                  double throughputQueriesPerSec) {
    std::string readmePath = "./README.md";
    std::ifstream in(readmePath);
    std::string content;
    if (in.is_open()) {
        std::ostringstream ss;
        ss << in.rdbuf();
        content = ss.str();
        in.close();
    }

    std::ostringstream tables;
    tables << "\n<!-- BENCHMARK_START -->\n";
    tables << "### Benchmark Performance Summary\n\n";
    tables << "| Metric | Measured Value |\n";
    tables << "| :--- | :--- |\n";
    tables << "| **Target Indexing Directory** | `" << directoryPath << "` |\n";
    tables << "| **Indexed Files Count** | " << filesCount << " |\n";
    tables << "| **Total Extracted Tokens** | " << totalTokensCount << " |\n";
    tables << "| **Unique Lexical Tokens** | " << uniqueTokens << " |\n";
    tables << "| **Index Build Time** | " << std::fixed << std::setprecision(2) << buildTimeMs << " ms |\n";
    tables << "| **Memory Consumption (RAM)** | " << std::fixed << std::setprecision(2) << ramMb << " MB |\n";
    tables << "| **Query Throughput** | " << std::fixed << std::setprecision(0) << throughputQueriesPerSec << " queries/sec |\n\n";

    tables << "### Algorithmic Comparison Benchmarks\n\n";
    tables << "| Comparison Scenario | Baseline Method (Avg Latency) | Optimized Method (Avg Latency) | Speedup Factor |\n";
    tables << "| :--- | :--- | :--- | :--- |\n";
    
    double lookupSpeedup = linearScanMs / (indexLookupMs > 0 ? indexLookupMs : 0.001);
    tables << "| **Search Lookup** | Linear File Scan: `" << std::fixed << std::setprecision(4) << linearScanMs << " ms` | Inverted Index: `" << indexLookupMs << " ms` | **" << std::fixed << std::setprecision(1) << lookupSpeedup << "x** |\n";
    
    double prefixSpeedup = prefixScanMs / (triePrefixMs > 0 ? triePrefixMs : 0.001);
    tables << "| **Prefix Autocomplete** | Linear Key Scan: `" << std::fixed << std::setprecision(4) << prefixScanMs << " ms` | Trie Tree: `" << triePrefixMs << " ms` | **" << std::fixed << std::setprecision(1) << prefixSpeedup << "x** |\n";
    
    double substringSpeedup = naiveMs / (kmpMs > 0 ? kmpMs : 0.001);
    tables << "| **Substring Search** | Naive Substring: `" << std::fixed << std::setprecision(4) << naiveMs << " ms` | KMP Algorithm: `" << kmpMs << " ms` | **" << std::fixed << std::setprecision(1) << substringSpeedup << "x** |\n";
    
    double sortingSpeedup = sortMs / (heapMs > 0 ? heapMs : 0.001);
    tables << "| **Top-K Retrieval** | Full Result Sort: `" << std::fixed << std::setprecision(4) << sortMs << " ms` | Min-Heap Filter: `" << heapMs << " ms` | **" << std::fixed << std::setprecision(1) << sortingSpeedup << "x** |\n";
    
    tables << "<!-- BENCHMARK_END -->\n";

    size_t startPos = content.find("<!-- BENCHMARK_START -->");
    size_t endPos = content.find("<!-- BENCHMARK_END -->");

    if (startPos != std::string::npos && endPos != std::string::npos) {
        content.replace(startPos, (endPos + std::string("<!-- BENCHMARK_END -->").length()) - startPos, tables.str());
    } else {
        content += tables.str();
    }

    std::ofstream out(readmePath);
    if (out.is_open()) {
        out << content;
        out.close();
        std::cout << "[ OK  ] Automatically updated README.md with benchmark results." << std::endl;
    } else {
        std::cerr << "[Warning] Failed to write README.md update." << std::endl;
    }
}

int main(int argc, char* argv[]) {
    std::string targetDir = "C:\\Users\\acer\\Music\\my dsa";
    if (argc > 1) {
        targetDir = argv[1];
    } else {
        std::cout << "Enter directory to index [Default: " << targetDir << "]: ";
        std::string input;
        std::getline(std::cin, input);
        StringUtils::trim(input);
        if (!input.empty()) {
            targetDir = input;
        }
    }

    std::cout << "\n==================================================" << std::endl;
    std::cout << "       SMART CODE SEARCH ENGINE - BENCHMARKER      " << std::endl;
    std::cout << "==================================================" << std::endl;
    std::cout << "Target Directory: " << targetDir << std::endl;
    std::cout << "Scanning directory recursively..." << std::endl;

    std::vector<std::string> files = FileSystem::getFilesRecursive(targetDir, {"cpp", "cc", "h", "hpp", "py", "java", "js"});
    if (files.empty()) {
        std::cerr << "[Error] No supported code files (.cpp, .h, .py, .java, .js) found in: " << targetDir << std::endl;
        return 1;
    }
    std::cout << "Found " << files.size() << " files. Starting indexing..." << std::endl;

    // Measure indexing time
    InvertedIndex index;
    Trie trie;
    std::vector<ParsedDocument> parsedDocs;
    parsedDocs.reserve(files.size());

    size_t initialRam = getRamUsage();
    auto startBuild = std::chrono::high_resolution_clock::now();

    size_t totalTokensCount = 0;
    for (const auto& file : files) {
        ParsedDocument doc = CodeParser::parse(file);
        index.addDocument(doc);
        parsedDocs.push_back(doc);
        totalTokensCount += doc.totalTokens;
        for (const auto& pair : doc.tokens) {
            trie.insert(pair.first);
        }
    }

    auto endBuild = std::chrono::high_resolution_clock::now();
    double buildTimeMs = std::chrono::duration<double, std::milli>(endBuild - startBuild).count();
    size_t finalRam = getRamUsage();
    double ramMb = static_cast<double>(finalRam - initialRam) / (1024.0 * 1024.0);
    if (ramMb < 0) ramMb = 0; // Guard against OS allocations

    size_t uniqueTokens = index.getUniqueTokenCount();
    std::cout << "Successfully indexed " << files.size() << " files." << std::endl;
    std::cout << "Total extracted tokens: " << totalTokensCount << std::endl;
    std::cout << "Unique tokens: " << uniqueTokens << std::endl;
    std::cout << "Build time: " << buildTimeMs << " ms" << std::endl;
    std::cout << "Memory consumption: " << ramMb << " MB" << std::endl;

    // Prepare query candidates (pick random keys from the index)
    std::vector<std::string> vocabulary;
    vocabulary.reserve(uniqueTokens);
    for (const auto& pair : index.getRawIndex()) {
        if (pair.first.length() > 3) {
            vocabulary.push_back(pair.first);
        }
    }
    if (vocabulary.empty()) {
        for (const auto& pair : index.getRawIndex()) {
            vocabulary.push_back(pair.first);
        }
    }

    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(vocabulary.begin(), vocabulary.end(), g);

    size_t queryCount = std::min(vocabulary.size(), size_t(100));
    std::cout << "\nRunning " << queryCount << " keyword searches for comparison..." << std::endl;

    // 1. Inverted Index vs Linear Scan
    double totalLookupTimeUs = 0;
    double totalLinearScanTimeUs = 0;

    for (size_t i = 0; i < queryCount; ++i) {
        const std::string& query = vocabulary[i];
        
        // Inverted Index (1,000 repetitions to get precise sub-microsecond metrics)
        auto t1 = std::chrono::high_resolution_clock::now();
        for (int rep = 0; rep < 1000; ++rep) {
            auto resIdx = index.lookup(query);
            (void)resIdx; // Prevent compiler from optimization removal
        }
        auto t2 = std::chrono::high_resolution_clock::now();
        totalLookupTimeUs += (std::chrono::duration<double, std::micro>(t2 - t1).count() / 1000.0);

        // Linear Scan
        auto t3 = std::chrono::high_resolution_clock::now();
        auto resLin = runLinearScan(parsedDocs, query);
        auto t4 = std::chrono::high_resolution_clock::now();
        totalLinearScanTimeUs += std::chrono::duration<double, std::micro>(t4 - t3).count();
    }

    double avgIndexLookupMs = (totalLookupTimeUs / queryCount) / 1000.0;
    double avgLinearScanMs = (totalLinearScanTimeUs / queryCount) / 1000.0;

    // 2. Prefix Autocomplete: Trie vs Linear Key Scan
    std::vector<std::string> prefixes;
    for (size_t i = 0; i < queryCount; ++i) {
        if (vocabulary[i].length() >= 3) {
            prefixes.push_back(vocabulary[i].substr(0, 3));
        }
    }
    if (prefixes.empty()) prefixes.push_back("a");

    double totalTrieTimeUs = 0;
    double totalPrefScanTimeUs = 0;

    for (const auto& pref : prefixes) {
        // Trie
        auto t1 = std::chrono::high_resolution_clock::now();
        auto resTrie = trie.getAutocomplete(pref, 10);
        auto t2 = std::chrono::high_resolution_clock::now();
        totalTrieTimeUs += std::chrono::duration<double, std::micro>(t2 - t1).count();

        // Linear prefix scan
        auto t3 = std::chrono::high_resolution_clock::now();
        auto resScan = runPrefixScan(index, pref);
        auto t4 = std::chrono::high_resolution_clock::now();
        totalPrefScanTimeUs += std::chrono::duration<double, std::micro>(t4 - t3).count();
    }

    double avgTriePrefixMs = (totalTrieTimeUs / prefixes.size()) / 1000.0;
    double avgPrefixScanMs = (totalPrefScanTimeUs / prefixes.size()) / 1000.0;

    // 3. Substring Search: KMP vs Naive Substring
    // Find the 10 largest files
    std::vector<std::string> sortedFiles = files;
    std::sort(sortedFiles.begin(), sortedFiles.end(), [](const std::string& a, const std::string& b) {
        std::string c1, c2;
        FileSystem::readFileContent(a, c1);
        FileSystem::readFileContent(b, c2);
        return c1.length() > c2.length();
    });

    std::vector<std::string> targetContents;
    for (size_t i = 0; i < std::min(sortedFiles.size(), size_t(10)); ++i) {
        std::string content;
        if (FileSystem::readFileContent(sortedFiles[i], content)) {
            targetContents.push_back(StringUtils::toLowerCopy(content));
        }
    }

    std::vector<std::string> patterns = {"for", "int", "class", "def", "if", "return", "void", "public"};
    double totalKmpTimeUs = 0;
    double totalNaiveTimeUs = 0;
    size_t kmpRuns = 0;

    for (const auto& content : targetContents) {
        if (content.length() < 100) continue;
        for (const auto& pat : patterns) {
            auto t1 = std::chrono::high_resolution_clock::now();
            auto resKmp = KmpSearch::searchKmp(content, pat);
            auto t2 = std::chrono::high_resolution_clock::now();
            totalKmpTimeUs += std::chrono::duration<double, std::micro>(t2 - t1).count();

            auto t3 = std::chrono::high_resolution_clock::now();
            auto resNaive = KmpSearch::searchNaive(content, pat);
            auto t4 = std::chrono::high_resolution_clock::now();
            totalNaiveTimeUs += std::chrono::duration<double, std::micro>(t4 - t3).count();
            
            kmpRuns++;
        }
    }

    double avgKmpMs = (kmpRuns > 0) ? (totalKmpTimeUs / kmpRuns) / 1000.0 : 0.0;
    double avgNaiveMs = (kmpRuns > 0) ? (totalNaiveTimeUs / kmpRuns) / 1000.0 : 0.0;

    // 4. Ranking Heap vs Full Sort
    // Find a keyword with many matching files
    std::string commonWord = "class";
    for (const auto& w : {"int", "for", "return", "if", "def", "public", "const"}) {
        if (index.lookup(w).size() > index.lookup(commonWord).size()) {
            commonWord = w;
        }
    }

    SearchEngine searchEngine(index, trie);
    Ranker ranker;

    double totalHeapTimeUs = 0;
    double totalSortTimeUs = 0;
    size_t searchRuns = 50;

    for (size_t i = 0; i < searchRuns; ++i) {
        auto t1 = std::chrono::high_resolution_clock::now();
        auto resHeap = searchEngine.search(commonWord, SearchType::KEYWORD, 10, ranker);
        auto t2 = std::chrono::high_resolution_clock::now();
        totalHeapTimeUs += std::chrono::duration<double, std::micro>(t2 - t1).count();

        auto t3 = std::chrono::high_resolution_clock::now();
        auto resSort = searchEngine.searchWithFullSort(commonWord, SearchType::KEYWORD, 10, ranker);
        auto t4 = std::chrono::high_resolution_clock::now();
        totalSortTimeUs += std::chrono::duration<double, std::micro>(t4 - t3).count();
    }

    double avgHeapMs = (totalHeapTimeUs / searchRuns) / 1000.0;
    double avgSortMs = (totalSortTimeUs / searchRuns) / 1000.0;

    // Throughput: queries per second for inverted index lookup
    double throughputQueriesPerSec = 0.0;
    if (totalLookupTimeUs > 0) {
        throughputQueriesPerSec = (queryCount * 1000000.0) / totalLookupTimeUs;
    }

    std::cout << "\n--------------------------------------------------" << std::endl;
    std::cout << "BENCHMARK PERFORMANCE COMPARISONS (Average Latency)" << std::endl;
    std::cout << "--------------------------------------------------" << std::endl;
    std::cout << "1. Keyword Lookup: " << std::endl;
    std::cout << "   - Linear Scan:      " << avgLinearScanMs << " ms" << std::endl;
    std::cout << "   - Inverted Index:   " << avgIndexLookupMs << " ms" << std::endl;
    std::cout << "   - Speedup:          " << (avgLinearScanMs / (avgIndexLookupMs > 0 ? avgIndexLookupMs : 0.001)) << "x" << std::endl;

    std::cout << "2. Prefix Autocomplete: " << std::endl;
    std::cout << "   - Prefix Scan:      " << avgPrefixScanMs << " ms" << std::endl;
    std::cout << "   - Trie Tree:        " << avgTriePrefixMs << " ms" << std::endl;
    std::cout << "   - Speedup:          " << (avgPrefixScanMs / (avgTriePrefixMs > 0 ? avgTriePrefixMs : 0.001)) << "x" << std::endl;

    std::cout << "3. Substring Search: " << std::endl;
    std::cout << "   - Naive Substring:  " << avgNaiveMs << " ms" << std::endl;
    std::cout << "   - KMP Algorithm:    " << avgKmpMs << " ms" << std::endl;
    std::cout << "   - Speedup:          " << (avgNaiveMs / (avgKmpMs > 0 ? avgKmpMs : 0.001)) << "x" << std::endl;

    std::cout << "4. Top-K Retrieval: " << std::endl;
    std::cout << "   - Full Result Sort: " << avgSortMs << " ms" << std::endl;
    std::cout << "   - Min-Heap Filter:  " << avgHeapMs << " ms" << std::endl;
    std::cout << "   - Speedup:          " << (avgSortMs / (avgHeapMs > 0 ? avgHeapMs : 0.001)) << "x" << std::endl;
    std::cout << "--------------------------------------------------" << std::endl;

    // Log to CSV
    std::string csvPath = "./benchmarks.csv";
    std::ofstream csv(csvPath);
    if (csv.is_open()) {
        csv << "Metric,BaselineMs,OptimizedMs,SpeedupFactor\n";
        csv << "KeywordSearch," << avgLinearScanMs << "," << avgIndexLookupMs << "," << (avgLinearScanMs / (avgIndexLookupMs > 0 ? avgIndexLookupMs : 0.001)) << "\n";
        csv << "PrefixAutocomplete," << avgPrefixScanMs << "," << avgTriePrefixMs << "," << (avgPrefixScanMs / (avgTriePrefixMs > 0 ? avgTriePrefixMs : 0.001)) << "\n";
        csv << "SubstringSearch," << avgNaiveMs << "," << avgKmpMs << "," << (avgNaiveMs / (avgKmpMs > 0 ? avgKmpMs : 0.001)) << "\n";
        csv << "TopKRetrieval," << avgSortMs << "," << avgHeapMs << "," << (avgSortMs / (avgHeapMs > 0 ? avgHeapMs : 0.001)) << "\n";
        csv << "IndexedFiles," << files.size() << ",0,0\n";
        csv << "TotalTokens," << totalTokensCount << ",0,0\n";
        csv << "UniqueTokens," << uniqueTokens << ",0,0\n";
        csv << "BuildTimeMs," << buildTimeMs << ",0,0\n";
        csv << "RamUsageMb," << ramMb << ",0,0\n";
        csv << "QueryThroughput," << throughputQueriesPerSec << ",0,0\n";
        csv.close();
        std::cout << "[ OK  ] Saved benchmark records to benchmarks.csv" << std::endl;
    }

    // Automatically update README.md
    updateReadme(targetDir, files.size(), uniqueTokens, totalTokensCount, buildTimeMs, ramMb,
                 avgIndexLookupMs, avgLinearScanMs, avgTriePrefixMs, avgPrefixScanMs,
                 avgKmpMs, avgNaiveMs, avgHeapMs, avgSortMs, throughputQueriesPerSec);

    return 0;
}
