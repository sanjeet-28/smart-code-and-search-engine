#ifndef FILE_SYSTEM_H
#define FILE_SYSTEM_H

#include <string>
#include <vector>

namespace FileSystem {

// Recursively lists all files in a directory matching specific extensions (e.g., ".cpp", ".py", etc.)
std::vector<std::string> getFilesRecursive(const std::string& directoryPath, const std::vector<std::string>& extensions);

// Reads the entire contents of a file into a string. Returns true on success.
bool readFileContent(const std::string& filePath, std::string& content);

// Gets the extension of a file in lowercase (e.g., "cpp", "py")
std::string getExtension(const std::string& filePath);

} // namespace FileSystem

#endif // FILE_SYSTEM_H
