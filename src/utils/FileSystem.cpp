#include "utils/FileSystem.h"
#include "utils/StringUtils.h"
#include <fstream>
#include <sstream>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#else
#include <filesystem>
#endif

namespace FileSystem {

#ifdef _WIN32
void traverseWin32(const std::string& dir, const std::vector<std::string>& extensions, std::vector<std::string>& files) {
    std::string searchPath = dir + "\\*";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);
    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }
    do {
        std::string name = findData.cFileName;
        if (name == "." || name == "..") {
            continue;
        }
        std::string fullPath = dir + "\\" + name;
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            traverseWin32(fullPath, extensions, files);
        } else {
            std::string ext = getExtension(fullPath);
            if (std::find(extensions.begin(), extensions.end(), ext) != extensions.end()) {
                files.push_back(fullPath);
            }
        }
    } while (FindNextFileA(hFind, &findData));
    FindClose(hFind);
}
#else
void traverseUnix(const std::string& dir, const std::vector<std::string>& extensions, std::vector<std::string>& files) {
    try {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(dir)) {
            if (entry.is_regular_file()) {
                std::string path = entry.path().string();
                std::string ext = getExtension(path);
                if (std::find(extensions.begin(), extensions.end(), ext) != extensions.end()) {
                    files.push_back(path);
                }
            }
        }
    } catch (...) {
        // Silently ignore access errors
    }
}
#endif

std::vector<std::string> getFilesRecursive(const std::string& directoryPath, const std::vector<std::string>& extensions) {
    std::vector<std::string> files;
    std::vector<std::string> lowerExts;
    for (const auto& ext : extensions) {
        lowerExts.push_back(StringUtils::toLowerCopy(ext));
    }
    
#ifdef _WIN32
    traverseWin32(directoryPath, lowerExts, files);
#else
    traverseUnix(directoryPath, lowerExts, files);
#endif
    return files;
}

bool readFileContent(const std::string& filePath, std::string& content) {
    std::ifstream file(filePath, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    content = ss.str();
    return true;
}

std::string getExtension(const std::string& filePath) {
    size_t dotPos = filePath.find_last_of('.');
    if (dotPos == std::string::npos) {
        return "";
    }
    size_t sepPos = filePath.find_last_of("/\\");
    if (sepPos != std::string::npos && sepPos > dotPos) {
        return "";
    }
    return StringUtils::toLowerCopy(filePath.substr(dotPos + 1));
}

} // namespace FileSystem
