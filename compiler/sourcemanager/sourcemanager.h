#ifndef SOURCE_MANAGER_H
#define SOURCE_MANAGER_H

#include <filesystem>
#include <optional>
#include <vector>
#include <string>
#include <unordered_map>

struct source_code
{
public:
    std::vector<std::string> lines;

    source_code() = default;
    
    explicit source_code(std::string content)
    {
        lines.emplace_back();
        for(char c : content) {
            if(c == '\n') {
                lines.emplace_back();
            } else if(c != '\r') {
                lines.back().push_back(c);
            }
        }
    }

    std::string getAll()
    {
        std::string s;
        for(std::size_t i=0; i < lines.size(); ++i){
            s.append(lines[i]);
            if(i + 1 < lines.size()) s.push_back('\n');
        }
        return s;
    }
};

class SourceManager
{
public:
    SourceManager() = default;
    ~SourceManager() = default;

    void addIncludeDirectory(const std::string& path);

    std::optional<std::string> getFileContent(const std::filesystem::path& path);

    std::optional<std::string> getSourceCode(const std::string& file);
    std::optional<std::string> getSourceCode(const std::string& file, const std::size_t line);

    std::optional<std::string> resolvePath(const std::string& path, const std::string& includingFile);

private:
    std::vector<std::string> m_includeDirs;

    // mappa file -> content
    std::unordered_map<std::filesystem::path, source_code> m_sources;
};


#endif //SOURCE_MANAGER_H