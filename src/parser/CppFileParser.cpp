#include "parser/CppFileParser.h"
#include "utils/Logger.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <set>
#include <filesystem>

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// Вспомогательные функции
// ---------------------------------------------------------------------------
namespace {

std::string trimStr(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool isCppKeyword(const std::string& w) {
    static const std::set<std::string> kw = {
        "if", "else", "for", "while", "do", "switch", "case", "return",
        "try", "catch", "throw", "new", "delete", "sizeof", "namespace",
        "using", "typedef", "template", "typename", "decltype", "auto"
    };
    return kw.count(w) > 0;
}

// Попытаться распознать объявление класса/структуры
// Возвращает имя класса или пустую строку
std::string tryMatchClass(const std::string& line) {
    // Примеры: "class Foo {", "struct Bar : Base {", "class Baz final {"
    static std::regex re(
        R"(^\s*(?:class|struct)\s+(\w+)\s*(?:final\s*)?(?::\s*.*?)?\s*(?:\{|;)?\s*$)"
    );
    std::smatch m;
    if (std::regex_search(line, m, re)) {
        return m[1].str();
    }
    return {};
}

// Попытаться распознать объявление функции/метода
// Возвращает {returnType, name, params} или пустые строки
//
// Поддерживает оба формата:
//   .h  : ReturnType funcName(params);
//   .cpp: ReturnType ClassName::funcName(params) {
struct FuncInfo { std::string ret, name, params; };
FuncInfo tryMatchFunc(const std::string& line) {
    // Группа 1: возвращаемый тип (ленивый)
    // (?:\w+::)* -- необязательный квалификатор класса (ClassName::)
    // Группа 2: имя функции
    // Группа 3: параметры
    static std::regex re(
        R"(^\s*(?:(?:virtual|static|inline|explicit|constexpr)\s+)*)"
        R"(([\w:*&<> ,]+?)\s+)"
        R"((?:\w+::)*(\w+)\s*)"
        R"(\(([^)]*)\)\s*)"
        R"((?:const\s*)?(?:noexcept\s*)?(?:override\s*)?(?:final\s*)?)"
        R"((?:\{|;|=\s*0|=\s*default|=\s*delete))"
    );
    std::smatch m;
    if (std::regex_search(line, m, re)) {
        std::string ret  = trimStr(m[1].str());
        std::string name = trimStr(m[2].str());
        std::string prms = trimStr(m[3].str());
        if (!isCppKeyword(name) && !isCppKeyword(ret) && !name.empty()) {
            return {ret, name, prms};
        }
    }
    return {};
}

} // namespace

// ---------------------------------------------------------------------------
// CppFileParser
// ---------------------------------------------------------------------------

CppFileParser::CppFileParser(std::shared_ptr<ICommentStrategy> strategy)
    : m_strategy(std::move(strategy)) {}

void CppFileParser::parse(const std::string& filePath, ProjectModel& model) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        Logger::error("Cannot open file: " + filePath);
        return;
    }

    std::vector<std::string> lines;
    {
        std::string line;
        while (std::getline(file, line)) lines.push_back(line);
    }

    FileNode fileNode;
    fileNode.name = fs::path(filePath).filename().string();
    fileNode.path = filePath;

    // Стек глубины фигурных скобок → определяем, внутри какого класса мы
    // ClassNode* currentClass → последний распознанный класс на глубине classDepth
    int braceDepth    = 0;
    int classDepth    = -1; // глубина, на которой открылся текущий класс
    ClassNode* curCls = nullptr;

    std::string pendingComment;
    bool hasPending = false;

    size_t i = 0;
    while (i < lines.size()) {
        std::string trimmed = trimStr(lines[i]);

        // ----------------------------------------------------------------
        // 1. Блок-комментарий /** ... */
        // ----------------------------------------------------------------
        if (trimmed.size() >= 3 && trimmed.substr(0, 3) == "/**") {
            // Найти закрывающий */
            std::string acc = trimmed.substr(3); // всё после /**
            size_t closePos = acc.find("*/");
            if (closePos != std::string::npos) {
                pendingComment = acc.substr(0, closePos);
            } else {
                // многострочный
                pendingComment = acc + "\n";
                ++i;
                while (i < lines.size()) {
                    std::string nl = trimStr(lines[i]);
                    size_t ep = nl.find("*/");
                    if (ep != std::string::npos) {
                        pendingComment += nl.substr(0, ep);
                        break;
                    }
                    pendingComment += nl + "\n";
                    ++i;
                }
            }
            hasPending = true;
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 2. Тройной слеш ///  (накапливаем последовательные строки)
        // ----------------------------------------------------------------
        if (trimmed.size() >= 3 && trimmed.substr(0, 3) == "///") {
            std::string acc = trimmed.substr(3) + "\n";
            while (i + 1 < lines.size()) {
                std::string next = trimStr(lines[i + 1]);
                if (next.size() >= 3 && next.substr(0, 3) == "///") {
                    ++i;
                    acc += next.substr(3) + "\n";
                } else {
                    break;
                }
            }
            pendingComment = acc;
            hasPending = true;
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 3. Обычный // комментарий — пропускаем, не сбрасываем pending
        // ----------------------------------------------------------------
        if (trimmed.size() >= 2 && trimmed.substr(0, 2) == "//" ) {
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 4. Обычный /* */ — пропускаем, сбрасываем pending
        // ----------------------------------------------------------------
        if (trimmed.size() >= 2 && trimmed.substr(0, 2) == "/*") {
            hasPending = false;
            pendingComment.clear();
            // Дожидаемся закрытия
            while (i < lines.size() && lines[i].find("*/") == std::string::npos)
                ++i;
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 5. Препроцессор — пропускаем
        // ----------------------------------------------------------------
        if (!trimmed.empty() && trimmed[0] == '#') {
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 6. Считаем скобки для отслеживания вложенности классов
        // ----------------------------------------------------------------
        for (char c : trimmed) {
            if      (c == '{') ++braceDepth;
            else if (c == '}') {
                if (braceDepth > 0) --braceDepth;
                // Если вышли из класса
                if (classDepth >= 0 && braceDepth <= classDepth) {
                    classDepth = -1;
                    curCls     = nullptr;
                }
            }
        }

        // ----------------------------------------------------------------
        // 7. Попытка распознать класс
        // ----------------------------------------------------------------
        std::string className = tryMatchClass(trimmed);
        if (!className.empty()) {
            ClassNode cls;
            cls.name = className;
            if (hasPending) {
                ParsedComment pc = m_strategy->extract(pendingComment);
                cls.brief      = pc.brief;
                cls.details    = pc.details;
                cls.documented = pc.valid;
            }
            fileNode.classes.push_back(std::move(cls));
            curCls     = &fileNode.classes.back();
            classDepth = braceDepth - 1; // скобка уже посчитана выше
            hasPending = false;
            pendingComment.clear();
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 8. Попытка распознать функцию / метод
        // ----------------------------------------------------------------
        FuncInfo fi = tryMatchFunc(trimmed);
        if (!fi.name.empty()) {
            FunctionNode func;
            func.name       = fi.name;
            func.returnType = fi.ret;
            func.params     = fi.params;
            if (hasPending) {
                ParsedComment pc = m_strategy->extract(pendingComment);
                func.brief      = pc.brief;
                func.details    = pc.details;
                func.documented = pc.valid;
            }
            // Добавляем в текущий класс (если внутри него) или в файл
            if (curCls != nullptr && braceDepth > classDepth + 1) {
                curCls->methods.push_back(std::move(func));
            } else {
                fileNode.functions.push_back(std::move(func));
            }
            hasPending = false;
            pendingComment.clear();
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 9. Любая другая непустая строка — сбрасываем pending comment
        // ----------------------------------------------------------------
        if (!trimmed.empty()) {
            hasPending = false;
            pendingComment.clear();
        }

        ++i;
    }

    model.addFile(std::move(fileNode));
    Logger::info("  Parsed: " + filePath);
}
