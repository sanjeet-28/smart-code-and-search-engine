#ifndef INVERTED_INDEX_H
#define INVERTED_INDEX_H

#include "parser/CodeParser.h"
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>

class InvertedIndex {
public:
    // Adds a parsed document to the index, merging occurrences.
    void addDocument(const ParsedDocument& doc);

    // Looks up a token (case-insensitive) and returns its posting list.
    std::vector<TokenOccurrence> lookup(const std::string& token) const;

    // Returns whether a file has already been indexed.
    bool hasDocument(const std::string& filePath) const;

    // Returns the number of unique tokens in the index.
    size_t getUniqueTokenCount() const;

    // Returns the number of files indexed.
    size_t getDocumentCount() const;

    // Clear the index.
    void clear();

    // Provides read access to the underlying map for benchmarking (e.g. simulating linear scan).
    const std::unordered_map<std::string, std::vector<TokenOccurrence>>& getRawIndex() const;

private:
    std::unordered_map<std::string, std::vector<TokenOccurrence>> index;
    std::unordered_set<std::string> indexedFiles;
};

#endif // INVERTED_INDEX_H
