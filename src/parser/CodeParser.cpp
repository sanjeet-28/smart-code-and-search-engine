#include "parser/CodeParser.h"
#include "utils/FileSystem.h"
#include "utils/StringUtils.h"
#include <cctype>
#include <algorithm>

namespace {
// Private helper to dispatch to language-specific role parsers
void parseCppInternal(const std::vector<CodeToken>& tokens, std::vector<uint8_t>& roles);
void parsePythonInternal(const std::vector<CodeToken>& tokens, std::vector<uint8_t>& roles);
void parseJavaInternal(const std::vector<CodeToken>& tokens, std::vector<uint8_t>& roles);
void parseJsInternal(const std::vector<CodeToken>& tokens, std::vector<uint8_t>& roles);
}

ParsedDocument CodeParser::parse(const std::string& filePath) {
    ParsedDocument doc;
    doc.filePath = filePath;
    
    std::string content;
    if (!FileSystem::readFileContent(filePath, content)) {
        doc.language = "unknown";
        return doc;
    }
    
    std::string ext = FileSystem::getExtension(filePath);
    if (ext == "cpp" || ext == "h" || ext == "hpp" || ext == "cc" || ext == "cxx") {
        doc.language = "cpp";
    } else if (ext == "py") {
        doc.language = "python";
    } else if (ext == "java") {
        doc.language = "java";
    } else if (ext == "js" || ext == "jsx" || ext == "ts" || ext == "tsx") {
        doc.language = "javascript";
    } else {
        doc.language = "unknown";
    }
    
    if (doc.language == "unknown") {
        std::vector<CodeToken> tokens = lexCode(content, "unknown");
        for (const auto& tok : tokens) {
            if (!tok.isSymbol) {
                doc.totalTokens++;
                std::string lowerText = StringUtils::toLowerCopy(tok.text);
                TokenOccurrence& occ = doc.tokens[lowerText];
                occ.filePath = filePath;
                occ.frequency++;
                if (occ.lineNumbers.empty() || occ.lineNumbers.back() != tok.lineNumber) {
                    occ.lineNumbers.push_back(tok.lineNumber);
                }
            }
        }
        return doc;
    }
    
    std::vector<CodeToken> tokens = lexCode(content, doc.language);
    std::vector<uint8_t> roles(tokens.size(), 0);
    
    if (doc.language == "cpp") {
        parseCppInternal(tokens, roles);
    } else if (doc.language == "python") {
        parsePythonInternal(tokens, roles);
    } else if (doc.language == "java") {
        parseJavaInternal(tokens, roles);
    } else if (doc.language == "javascript") {
        parseJsInternal(tokens, roles);
    }
    
    // Construct global occurrences
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (!tokens[i].isSymbol) {
            doc.totalTokens++;
            std::string lowerText = StringUtils::toLowerCopy(tokens[i].text);
            
            // Determine if token is a keyword
            bool isKw = false;
            if (doc.language == "cpp" && getCppKeywords().count(tokens[i].text)) isKw = true;
            else if (doc.language == "python" && getPythonKeywords().count(tokens[i].text)) isKw = true;
            else if (doc.language == "java" && getJavaKeywords().count(tokens[i].text)) isKw = true;
            else if (doc.language == "javascript" && getJsKeywords().count(tokens[i].text)) isKw = true;
            
            uint8_t finalRole = roles[i];
            if (isKw) {
                finalRole |= ROLE_KEYWORD;
            }
            
            TokenOccurrence& occ = doc.tokens[lowerText];
            occ.filePath = filePath;
            occ.frequency++;
            occ.roles |= finalRole;
            if (occ.lineNumbers.empty() || occ.lineNumbers.back() != tokens[i].lineNumber) {
                occ.lineNumbers.push_back(tokens[i].lineNumber);
            }
        }
    }
    
    return doc;
}

std::vector<CodeToken> CodeParser::lexCode(const std::string& content, const std::string& lang) {
    std::vector<CodeToken> tokens;
    size_t i = 0;
    size_t n = content.length();
    uint32_t currentLine = 1;

    while (i < n) {
        char c = content[i];

        if (c == '\n') {
            currentLine++;
            i++;
            continue;
        }

        // Handle C-style comments and strings (C++, Java, JS)
        if (lang == "cpp" || lang == "java" || lang == "javascript") {
            if (c == '/' && i + 1 < n && content[i + 1] == '/') {
                i += 2;
                while (i < n && content[i] != '\n') {
                    i++;
                }
                continue;
            }
            if (c == '/' && i + 1 < n && content[i + 1] == '*') {
                i += 2;
                while (i + 1 < n && !(content[i] == '*' && content[i + 1] == '/')) {
                    if (content[i] == '\n') currentLine++;
                    i++;
                }
                i += 2;
                continue;
            }
            if (c == '"' || c == '\'') {
                char quote = c;
                i++;
                while (i < n && content[i] != quote) {
                    if (content[i] == '\\' && i + 1 < n) {
                        if (content[i + 1] == '\n') currentLine++;
                        i += 2;
                    } else {
                        if (content[i] == '\n') currentLine++;
                        i++;
                    }
                }
                if (i < n) i++;
                continue;
            }
            if (lang == "javascript" && c == '`') {
                i++;
                while (i < n && content[i] != '`') {
                    if (content[i] == '\\' && i + 1 < n) {
                        if (content[i + 1] == '\n') currentLine++;
                        i += 2;
                    } else {
                        if (content[i] == '\n') currentLine++;
                        i++;
                    }
                }
                if (i < n) i++;
                continue;
            }
        }

        // Handle Python comments and strings
        if (lang == "python") {
            if (c == '"' && i + 2 < n && content[i + 1] == '"' && content[i + 2] == '"') {
                i += 3;
                while (i + 2 < n && !(content[i] == '"' && content[i + 1] == '"' && content[i + 2] == '"')) {
                    if (content[i] == '\n') currentLine++;
                    i++;
                }
                i += 3;
                continue;
            }
            if (c == '\'' && i + 2 < n && content[i + 1] == '\'' && content[i + 2] == '\'') {
                i += 3;
                while (i + 2 < n && !(content[i] == '\'' && content[i + 1] == '\'' && content[i + 2] == '\'')) {
                    if (content[i] == '\n') currentLine++;
                    i++;
                }
                i += 3;
                continue;
            }
            if (c == '#') {
                i++;
                while (i < n && content[i] != '\n') {
                    i++;
                }
                continue;
            }
            if (c == '"' || c == '\'') {
                char quote = c;
                i++;
                while (i < n && content[i] != quote) {
                    if (content[i] == '\\' && i + 1 < n) {
                        if (content[i + 1] == '\n') currentLine++;
                        i += 2;
                    } else {
                        if (content[i] == '\n') currentLine++;
                        i++;
                    }
                }
                if (i < n) i++;
                continue;
            }
        }

        if (std::isspace(static_cast<unsigned char>(c))) {
            i++;
            continue;
        }

        // Alphanumeric/Identifier scan
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
            std::string tokText;
            while (i < n && (std::isalnum(static_cast<unsigned char>(content[i])) || content[i] == '_')) {
                tokText += content[i];
                i++;
            }
            CodeToken tok;
            tok.text = tokText;
            tok.lineNumber = currentLine;
            tok.isSymbol = false;
            tokens.push_back(tok);
            continue;
        }

        // Otherwise a symbol
        CodeToken tok;
        tok.text = std::string(1, c);
        tok.lineNumber = currentLine;
        tok.isSymbol = true;
        tokens.push_back(tok);
        i++;
    }

    return tokens;
}

namespace {

void parseCppInternal(const std::vector<CodeToken>& tokens, std::vector<uint8_t>& roles) {
    size_t n = tokens.size();
    for (size_t i = 0; i < n; ++i) {
        if (tokens[i].isSymbol) continue;
        
        // Class/struct detection
        if ((tokens[i].text == "class" || tokens[i].text == "struct") && i + 1 < n) {
            if (!tokens[i+1].isSymbol) {
                roles[i+1] |= ROLE_CLASS;
            }
        }
        
        // Function detection
        if (i + 1 < n && tokens[i+1].text == "(") {
            std::string name = tokens[i].text;
            if (name != "if" && name != "while" && name != "for" && name != "switch" && name != "catch" &&
                name != "function" && name != "class" && name != "struct" && name != "return" && name != "sizeof") {
                roles[i] |= ROLE_FUNCTION;
            }
        }
        
        // Variable detection: Type VarName = / ; / ,
        if (i >= 1 && i + 1 < n) {
            if (!tokens[i].isSymbol && !tokens[i-1].isSymbol) {
                std::string typeName = tokens[i-1].text;
                if (typeName != "return" && typeName != "else" && typeName != "class" && typeName != "struct" &&
                    typeName != "public" && typeName != "private" && typeName != "protected" && typeName != "using" &&
                    typeName != "namespace" && typeName != "typedef" && typeName != "template") {
                    
                    if (tokens[i+1].text == ";" || tokens[i+1].text == "=" || tokens[i+1].text == ",") {
                        roles[i] |= ROLE_VARIABLE;
                    }
                }
            }
        }
    }
}

void parsePythonInternal(const std::vector<CodeToken>& tokens, std::vector<uint8_t>& roles) {
    size_t n = tokens.size();
    for (size_t i = 0; i < n; ++i) {
        if (tokens[i].isSymbol) continue;
        
        // Class
        if (tokens[i].text == "class" && i + 1 < n) {
            if (!tokens[i+1].isSymbol) {
                roles[i+1] |= ROLE_CLASS;
            }
        }
        
        // Function
        if (tokens[i].text == "def" && i + 1 < n) {
            if (!tokens[i+1].isSymbol) {
                roles[i+1] |= ROLE_FUNCTION;
            }
        }
        
        // Variable (Assignment)
        if (i + 1 < n && tokens[i+1].text == "=") {
            roles[i] |= ROLE_VARIABLE;
        }
    }
}

void parseJavaInternal(const std::vector<CodeToken>& tokens, std::vector<uint8_t>& roles) {
    size_t n = tokens.size();
    for (size_t i = 0; i < n; ++i) {
        if (tokens[i].isSymbol) continue;
        
        // Class/interface/enum
        if ((tokens[i].text == "class" || tokens[i].text == "interface" || tokens[i].text == "enum") && i + 1 < n) {
            if (!tokens[i+1].isSymbol) {
                roles[i+1] |= ROLE_CLASS;
            }
        }
        
        // Function
        if (i + 1 < n && tokens[i+1].text == "(") {
            std::string name = tokens[i].text;
            if (name != "if" && name != "while" && name != "for" && name != "switch" && name != "catch" &&
                name != "class" && name != "interface" && name != "return" && name != "new") {
                roles[i] |= ROLE_FUNCTION;
            }
        }
        
        // Variable
        if (i >= 1 && i + 1 < n) {
            if (!tokens[i].isSymbol && !tokens[i-1].isSymbol) {
                std::string typeName = tokens[i-1].text;
                if (typeName != "return" && typeName != "else" && typeName != "class" && typeName != "interface" &&
                    typeName != "public" && typeName != "private" && typeName != "protected" && typeName != "import" &&
                    typeName != "package" && typeName != "throws" && typeName != "new") {
                    
                    if (tokens[i+1].text == ";" || tokens[i+1].text == "=" || tokens[i+1].text == ",") {
                        roles[i] |= ROLE_VARIABLE;
                    }
                }
            }
        }
    }
}

void parseJsInternal(const std::vector<CodeToken>& tokens, std::vector<uint8_t>& roles) {
    size_t n = tokens.size();
    for (size_t i = 0; i < n; ++i) {
        if (tokens[i].isSymbol) continue;
        
        // Class
        if (tokens[i].text == "class" && i + 1 < n) {
            if (!tokens[i+1].isSymbol) {
                roles[i+1] |= ROLE_CLASS;
            }
        }
        
        // Function
        if (tokens[i].text == "function" && i + 1 < n) {
            if (!tokens[i+1].isSymbol) {
                roles[i+1] |= ROLE_FUNCTION;
            }
        }
        
        // Method
        if (i + 1 < n && tokens[i+1].text == "(") {
            std::string name = tokens[i].text;
            if (name != "if" && name != "while" && name != "for" && name != "switch" && name != "catch" &&
                name != "function" && name != "class" && name != "return" && name != "new" && name != "typeof") {
                roles[i] |= ROLE_FUNCTION;
            }
        }
        
        // Variable
        if (i >= 1) {
            if (tokens[i-1].text == "const" || tokens[i-1].text == "let" || tokens[i-1].text == "var") {
                roles[i] |= ROLE_VARIABLE;
            }
        }
    }
}

} // namespace

const std::unordered_set<std::string>& CodeParser::getCppKeywords() {
    static const std::unordered_set<std::string> keywords = {
        "alignas", "alignof", "and", "and_eq", "asm", "atomic_cancel", "atomic_commit", 
        "atomic_noexcept", "auto", "bitand", "bitor", "bool", "break", "case", "catch", 
        "char", "char16_t", "char32_t", "class", "compl", "concept", "const", "constexpr", 
        "const_cast", "continue", "decltype", "default", "delete", "do", "double", 
        "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "float", 
        "for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace", 
        "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq", "private", 
        "protected", "public", "register", "reinterpret_cast", "requires", "return", 
        "short", "signed", "sizeof", "static", "static_assert", "static_cast", "struct", 
        "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef", 
        "typeid", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", 
        "wchar_t", "while", "xor", "xor_eq"
    };
    return keywords;
}

const std::unordered_set<std::string>& CodeParser::getPythonKeywords() {
    static const std::unordered_set<std::string> keywords = {
        "False", "None", "True", "and", "as", "assert", "async", "await", "break", 
        "class", "continue", "def", "del", "elif", "else", "except", "finally", "for", 
        "from", "global", "if", "import", "in", "is", "lambda", "nonlocal", "not", "or", 
        "pass", "raise", "return", "try", "while", "with", "yield"
    };
    return keywords;
}

const std::unordered_set<std::string>& CodeParser::getJavaKeywords() {
    static const std::unordered_set<std::string> keywords = {
        "abstract", "assert", "boolean", "break", "byte", "case", "catch", "char", 
        "class", "const", "continue", "default", "do", "double", "else", "enum", 
        "extends", "final", "finally", "float", "for", "goto", "if", "implements", 
        "import", "instanceof", "int", "interface", "long", "native", "new", "package", 
        "private", "protected", "public", "return", "short", "static", "strictfp", 
        "super", "switch", "synchronized", "this", "throw", "throws", "transient", 
        "try", "void", "volatile", "while"
    };
    return keywords;
}

const std::unordered_set<std::string>& CodeParser::getJsKeywords() {
    static const std::unordered_set<std::string> keywords = {
        "break", "case", "catch", "class", "const", "continue", "debugger", "default", 
        "delete", "do", "else", "export", "extends", "finally", "for", "function", "if", 
        "import", "in", "instanceof", "new", "return", "super", "switch", "this", "throw", 
        "try", "typeof", "var", "void", "while", "with", "yield", "let", "static", "await", 
        "async"
    };
    return keywords;
}
