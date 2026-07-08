#ifndef CODE_PARSER_H
#define CODE_PARSER_H

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

enum TokenRole : uint8_t {
    ROLE_KEYWORD  = 1 << 0,
    ROLE_CLASS    = 1 << 1,
    ROLE_FUNCTION = 1 << 2,
    ROLE_VARIABLE = 1 << 3
};

struct TokenOccurrence {
    std::string filePath;
    uint32_t frequency = 0;
    std::vector<uint32_t> lineNumbers;
    uint8_t roles = 0; // Bitmask of TokenRole
};

struct ParsedDocument {
    std::string filePath;
    std::string language; // "cpp", "python", "java", "javascript", "unknown"
    std::unordered_map<std::string, TokenOccurrence> tokens;
    uint32_t totalTokens = 0;
};

// Represents a lexed token from the code
struct CodeToken {
    std::string text;
    uint32_t lineNumber = 0;
    bool isSymbol = false;
};

class CodeParser {
public:
    // Parses a source code file and returns a ParsedDocument containing token frequencies, locations, and roles.
    static ParsedDocument parse(const std::string& filePath);

private:
    // Lexical analyzer to convert code into a stream of clean tokens (removing comments and string literals)
    static std::vector<CodeToken> lexCode(const std::string& content, const std::string& lang);

    // Language-specific parser logic that works on the lexed token stream
    static void parseCpp(const std::vector<CodeToken>& tokens, ParsedDocument& doc);
    static void parsePython(const std::vector<CodeToken>& tokens, ParsedDocument& doc);
    static void parseJava(const std::vector<CodeToken>& tokens, ParsedDocument& doc);
    static void parseJs(const std::vector<CodeToken>& tokens, ParsedDocument& doc);

    // Helpers to identify keywords
    static const std::unordered_set<std::string>& getCppKeywords();
    static const std::unordered_set<std::string>& getPythonKeywords();
    static const std::unordered_set<std::string>& getJavaKeywords();
    static const std::unordered_set<std::string>& getJsKeywords();
};

#endif // CODE_PARSER_H
