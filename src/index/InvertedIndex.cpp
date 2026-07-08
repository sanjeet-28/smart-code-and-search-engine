#include "index/InvertedIndex.h"
#include "utils/StringUtils.h"

void InvertedIndex::addDocument(const ParsedDocument& doc) {
    if (indexedFiles.count(doc.filePath)) {
        return; // Avoid indexing the same file twice
    }

    for (const auto& pair : doc.tokens) {
        const std::string& tokenText = pair.first; // Already lowercased by CodeParser
        const TokenOccurrence& occ = pair.second;
        
        index[tokenText].push_back(occ);
    }

    indexedFiles.insert(doc.filePath);
}

std::vector<TokenOccurrence> InvertedIndex::lookup(const std::string& token) const {
    std::string lowerToken = StringUtils::toLowerCopy(token);
    auto it = index.find(lowerToken);
    if (it != index.end()) {
        return it->second;
    }
    return {};
}

bool InvertedIndex::hasDocument(const std::string& filePath) const {
    return indexedFiles.count(filePath) > 0;
}

size_t InvertedIndex::getUniqueTokenCount() const {
    return index.size();
}

size_t InvertedIndex::getDocumentCount() const {
    return indexedFiles.size();
}

void InvertedIndex::clear() {
    index.clear();
    indexedFiles.clear();
}

const std::unordered_map<std::string, std::vector<TokenOccurrence>>& InvertedIndex::getRawIndex() const {
    return index;
}
