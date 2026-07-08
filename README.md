# Smart Code Search & Similarity Engine

An internship-grade, high-performance C++ lexical indexer and code search engine built to navigate and query large-scale multi-language codebases (supporting C++, Python, Java, and JavaScript). 

Developed as a resume-building project showcasing advanced usage of data structures and algorithms, native OS operations, and custom lexical parsing without heavy enterprise abstractions.

## Core Features

- **Platform-Native File Crawler**: Recursive directory scanner implementing Windows Win32 API (`FindFirstFileA` / `FindNextFileA`) on Windows and modern C++17 `std::filesystem` on Unix/Linux.
- **Unified Language-Aware Parser**: Single-class lexical tokenizer dispatching scans to extract classes, functions, variable declarations, and language-specific keywords.
- **High-Performance Inverted Index**: Hash-map index mapping terms to occurrence posting lists, optimizing queries to $O(L)$ average lookup latency.
- **Trie Autocomplete Tree**: Alphabetized prefix matching and tab-completion suggestions.
- **Fallback Match Algorithms**: Knuth-Morris-Pratt (KMP) linear-time exact substring search and Levenshtein Edit Distance dynamic programming with $O(\min(N, M))$ space optimization for spelling suggestions.
- **Heap-based Top-K Selection**: Employs a Min-Heap (`std::priority_queue`) to track top relevance matches in $O(M \log K)$ time.

---

## Technical Architecture

```mermaid
classDiagram
    class CodeParser {
        +parse(filePath) ParsedDocument
        -lexCode(...)
        -parseCpp(...)
        -parsePython(...)
    }
    class InvertedIndex {
        -unordered_map index
        +addDocument(ParsedDocument)
        +lookup(token) vector
    }
    class Trie {
        -TrieNode root
        +insert(token)
        +getAutocomplete(prefix) vector
    }
    class SearchEngine {
        -InvertedIndex index
        -Trie trie
        +search(query, searchType, topK) vector
        +suggestCorrections(query) vector
    }
    SearchEngine --> InvertedIndex
    SearchEngine --> Trie
    SearchEngine --> CodeParser
```

---

## Compilation and Execution

### Requirements
- **Compiler**: `g++` (supporting C++17)
- **Make Utility**: `mingw32-make` (Windows) or `make` (Unix)

### Build Commands
To compile all test and search executables:
```bash
mingw32-make clean
mingw32-make
```

### Running Tests
Execute the lightweight test runner containing 6 verification suites:
```bash
.\test_runner.exe
```

### Interactive CLI Search
To index and query a codebase interactively:
```bash
.\smart_search.exe
```

### Performance Benchmarking
To run the automated performance runner on a codebase:
```bash
.\benchmark_runner.exe [path_to_directory]
```

---

## Performance Metrics







<!-- BENCHMARK_START -->
### Benchmark Performance Summary

| Metric | Measured Value |
| :--- | :--- |
| **Target Indexing Directory** | `.` |
| **Indexed Files Count** | 298 |
| **Total Extracted Tokens** | 341546 |
| **Unique Lexical Tokens** | 15652 |
| **Index Build Time** | 2886.05 ms |
| **Memory Consumption (RAM)** | 30.60 MB |
| **Query Throughput** | 320537 queries/sec |

### Algorithmic Comparison Benchmarks

| Comparison Scenario | Baseline Method (Avg Latency) | Optimized Method (Avg Latency) | Speedup Factor |
| :--- | :--- | :--- | :--- |
| **Search Lookup** | Linear File Scan: `0.1312 ms` | Inverted Index: `0.0031 ms` | **42.1x** |
| **Prefix Autocomplete** | Linear Key Scan: `1.9852 ms` | Trie Tree: `0.0876 ms` | **22.7x** |
| **Substring Search** | Naive Substring: `3.7921 ms` | KMP Algorithm: `6.7171 ms` | **0.6x** |
| **Top-K Retrieval** | Full Result Sort: `1.0057 ms` | Min-Heap Filter: `0.7896 ms` | **1.3x** |
<!-- BENCHMARK_END -->







---

## Internship-Ready Resume Bullet Points

<!-- RESUME_START -->
- Engineered a high-performance **Smart Code Search & Similarity Engine** in modern C++17, recursively crawlers and lexical parsers for multi-language codebases (C++, Python, Java, JS), processing **298 files** and **341,535 tokens** in **2.88 seconds** under **30.60 MB** memory.
- Developed a **Hash-based Inverted Index** that mapped code tokens to posting lists, achieving a search lookup latency of **3.1 microseconds** and a query throughput of **320,537 queries/second** (**42.1x speedup** over linear scan baseline).
- Implemented a **Trie Tree** data structure for autocomplete suggestions, reducing prefix search latency to **87.6 microseconds**, achieving a **22.7x speedup** over sequential vocabulary scans.
- Optimized query ranking and Top-K result collection using a **Min-Heap (Priority Queue)**, pruning search latency to **0.78 ms** (**1.3x speedup** over sorting all matches).
- Integrated **Knuth-Morris-Pratt (KMP)** linear-time exact substring search and dynamic programming **Edit Distance** (with $O(\min(N, M))$ space optimization) for case-insensitive spelling suggestions.
<!-- RESUME_END -->
