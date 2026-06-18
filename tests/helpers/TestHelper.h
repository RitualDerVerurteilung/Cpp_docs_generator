#pragma once
#include <string>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include "model/FileNode.h"
#include "model/ClassNode.h"
#include "model/FunctionNode.h"
#include "model/ProjectModel.h"

namespace TestHelper {

namespace fs = std::filesystem;

class TempFile {
public:
    TempFile(const std::string& extension, const std::string& content) {
        m_path = fs::temp_directory_path() /
                 ("docgen_test_" + std::to_string(reinterpret_cast<uintptr_t>(this)) + extension);
        std::ofstream f(m_path);
        if (!f.is_open()) throw std::runtime_error("Cannot create temp file: " + m_path.string());
        f << content;
    }
    ~TempFile() { std::error_code ec; fs::remove(m_path, ec); }
    std::string path() const { return m_path.string(); }
private:
    fs::path m_path;
};

class TempDir {
public:
    TempDir() {
        m_path = fs::temp_directory_path() /
                 ("docgen_dir_" + std::to_string(reinterpret_cast<uintptr_t>(this)));
        fs::create_directories(m_path);
    }
    ~TempDir() { std::error_code ec; fs::remove_all(m_path, ec); }
    std::string path() const { return m_path.string(); }
    void writeFile(const std::string& name, const std::string& content) {
        std::ofstream f(m_path / name);
        f << content;
    }
private:
    fs::path m_path;
};

inline std::string readFile(const std::string& path) {
    std::ifstream f(path);
    return std::string(std::istreambuf_iterator<char>(f),
                       std::istreambuf_iterator<char>());
}

inline FileNode makeFileNode(const std::string& name,
                             bool docFile = false,
                             const std::string& brief = "") {
    FileNode f;
    f.name = name; f.path = "/fake/" + name;
    f.documented = docFile; f.brief = brief;
    return f;
}

inline ClassNode makeClass(const std::string& name,
                           bool documented = true,
                           const std::string& brief = "A class") {
    ClassNode c;
    c.name = name; c.documented = documented; c.brief = brief;
    return c;
}

inline FunctionNode makeFunc(const std::string& name,
                             bool documented = true,
                             const std::string& ret = "void",
                             const std::string& brief = "A function") {
    FunctionNode f;
    f.name = name; f.returnType = ret;
    f.documented = documented; f.brief = brief;
    return f;
}

} // namespace TestHelper
