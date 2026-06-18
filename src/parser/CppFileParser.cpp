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
        "using", "typedef", "template", "typename", "decltype", "auto",
        "const", "static", "inline", "virtual", "explicit", "constexpr",
        "public", "protected", "private"
    };
    return kw.count(w) > 0;
}

// Попытаться распознать объявление класса/структуры.
// Возвращает имя класса или пустую строку.
std::string tryMatchClass(const std::string& line) {
    static std::regex re(
        R"(^\s*(?:class|struct)\s+(\w+)\s*(?:final\s*)?(?::\s*.*?)?\s*(?:\{|;)?\s*$)"
    );
    std::smatch m;
    if (std::regex_search(line, m, re)) {
        return m[1].str();
    }
    return {};
}

// Описание распознанной функции/метода
struct FuncInfo { std::string ret, name, params, qualifier; };

// Попытаться распознать объявление/определение функции или метода.
//
// Поддерживаемые форматы:
//   Объявления (.h):   ReturnType funcName(params);
//                      ReturnType funcName(params) const;
//                      ReturnType funcName(params) = 0;
//   Определения (.cpp): ReturnType ClassName::funcName(params) {
//                       ReturnType ClassName::funcName(params) const {
//
// Ключевые требования:
//   - строка должна заканчиваться на { ; = 0 = default = delete
//   - имя функции — простой идентификатор (\w+), не ключевое слово
//   - тип возврата не должен быть пустым
//   - строка НЕ должна быть вызовом функции (имя перед ( должно иметь
//     квалификатор Класс:: ИЛИ строка начинается с типа возврата, а
//     не с отступа-вызова внутри тела)
FuncInfo tryMatchFunc(const std::string& line) {
    // Регулярное выражение разбивает строку на:
    //   m[1] — возвращаемый тип (может содержать пробелы, *, &, <, >, ::)
    //   m[2] — опциональный квалификатор класса "ClassName::" (без последнего ::)
    //   m[3] — имя функции
    //   m[4] — параметры (всё внутри первой пары скобок)
    static std::regex re(
        // опциональные спецификаторы
        R"(^\s*(?:(?:virtual|static|inline|explicit|constexpr|friend)\s+)*)"
        // тип возврата: слова, пробелы, ::, *, &, <, >
        R"(((?:(?:const\s+)?[\w:*&<>, ]+?)\s+))"
        // опциональный квалификатор класса: Слово:: (захватываем без последнего ::)
        R"(((?:\w+::)+)?)"
        // имя функции
        R"((\w+)\s*)"
        // параметры (не захватываем вложенные скобки шаблонов — берём до первой ')')
        R"(\(([^)]*)\)\s*)"
        // опциональные суффиксы
        R"((?:const\s*)?(?:noexcept(?:\([^)]*\))?\s*)?(?:override\s*)?(?:final\s*)?)"
        // обязательный терминатор
        R"((?:->[\w:*& <>]*\s*)?)"
        R"((?:\{|;|=\s*(?:0|default|delete)))"
    );

    std::smatch m;
    if (!std::regex_search(line, m, re)) return {};

    std::string ret       = trimStr(m[1].str());
    std::string qualifier = m[2].matched ? trimStr(m[2].str()) : "";
    std::string name      = trimStr(m[3].str());
    std::string params    = trimStr(m[4].str());

    if (name.empty() || ret.empty()) return {};
    if (isCppKeyword(name) || isCppKeyword(ret)) return {};

    // Отсекаем ложные срабатывания на вызовы функций внутри тела:
    // вызов выглядит как `SomeFunc(args)` или `obj.method(args)` —
    // у него нет возвращаемого типа перед именем.
    // Если нет квалификатора (ClassName::), тип возврата обязан быть
    // базовым C++ типом или простым именем без точки/стрелки.
    // Отфильтруем типичные конструкторы-вызовы: тип "std::string line" — это
    // объявление переменной, но не функция.
    // Надёжный признак функции: либо есть квалификатор ClassName::,
    // либо тип заканчивается на *, & или является словом (не сложным выражением
    // с пространствами имён std::).
    // Самый простой и надёжный фильтр: строка вида `Type varname(...)` где
    // Type — это имя типа, а varname — не содержит :: — это может быть
    // конструктор локальной переменной. Допускаем только если:
    //   1. есть квалификатор (это точно метод: Foo::bar)
    //   2. ИЛИ строка НЕ внутри тела функции — но мы не отслеживаем это надёжно
    // Вместо этого используем более строгий фильтр на тип возврата:
    // тип должен быть одним из базовых или заканчиваться на * / &.

    // Дополнительная проверка: отсекаем объявления переменных-объектов
    // вида `std::istringstream ss(rawText)` — у них тип содержит "::" и
    // нет квалификатора функции. Такие строки — инициализации, не функции.
    // Признак: тип содержит "::" БЕЗ квалификатора (Foo::) у имени.
    if (qualifier.empty() && ret.find("::") != std::string::npos) {
        // Это скорее всего объявление переменной типа std::something
        return {};
    }

    // Отсекаем вызовы-в-теле: Logger::info("msg") — здесь qualifier="Logger::",
    // но тип возврата пустой или будет захвачен как Logger. В нашем случае
    // qualifier совпадёт с ret — значит это вызов, а не определение.
    // Например: `Logger::info(...)` → ret="Logger", qualifier="" → уже
    // отфильтровано выше (ret не содержит ::, но нет qualifier). Ок.
    // `ctx.sourceFiles.push_back(...)` — не матчится (нет пробела перед именем).

    return {ret, name, params, qualifier};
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

    // Стек глубины фигурных скобок → определяем, внутри какого класса мы.
    // classDepth — глубина на которой открылся текущий класс ({).
    int braceDepth = 0;
    int classDepth = -1;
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
            std::string acc = trimmed.substr(3);
            size_t closePos = acc.find("*/");
            if (closePos != std::string::npos) {
                pendingComment = acc.substr(0, closePos);
            } else {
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
        // 2. Тройной слеш /// (накапливаем последовательные строки)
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
        if (trimmed.size() >= 2 && trimmed.substr(0, 2) == "//") {
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 4. Обычный /* */ — пропускаем, сбрасываем pending
        // ----------------------------------------------------------------
        if (trimmed.size() >= 2 && trimmed.substr(0, 2) == "/*") {
            hasPending = false;
            pendingComment.clear();
            while (i < lines.size() && lines[i].find("*/") == std::string::npos)
                ++i;
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 5. Препроцессор — пропускаем, не сбрасываем pending
        //    (#include, #pragma, #define etc. не прерывают комментарий)
        // ----------------------------------------------------------------
        if (!trimmed.empty() && trimmed[0] == '#') {
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 6. Пустая строка — не сбрасываем pending (комментарий отделён
        //    от определения пустой строкой — допускаем это)
        // ----------------------------------------------------------------
        if (trimmed.empty()) {
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 7. Строки-закрытия скобок (только '}' или '};') — обновляем
        //    вложенность, но НЕ сбрасываем pending comment.
        // ----------------------------------------------------------------
        if (trimmed == "}" || trimmed == "};") {
            if (braceDepth > 0) --braceDepth;
            if (classDepth >= 0 && braceDepth <= classDepth) {
                classDepth = -1;
                curCls     = nullptr;
            }
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 8. Считаем скобки для отслеживания вложенности классов.
        //    Делаем это ДО попыток матча, чтобы знать текущую глубину.
        // ----------------------------------------------------------------
        int depthBefore = braceDepth;
        for (char c : trimmed) {
            if      (c == '{') ++braceDepth;
            else if (c == '}') {
                if (braceDepth > 0) --braceDepth;
                if (classDepth >= 0 && braceDepth <= classDepth) {
                    classDepth = -1;
                    curCls     = nullptr;
                }
            }
        }

        // ----------------------------------------------------------------
        // 9. Попытка распознать класс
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
            classDepth = depthBefore; // глубина ДО обработки строки
            hasPending = false;
            pendingComment.clear();
            ++i;
            continue;
        }

        // ----------------------------------------------------------------
        // 10. Попытка распознать функцию / метод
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
            // Метод класса: только если мы внутри тела класса
            // (глубина была на уровне classDepth+1 до обработки строки)
            if (curCls != nullptr && depthBefore == classDepth + 1) {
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
        // 11. Любая другая непустая строка — сбрасываем pending comment
        // ----------------------------------------------------------------
        hasPending = false;
        pendingComment.clear();

        ++i;
    }

    model.addFile(std::move(fileNode));
    Logger::info("  Parsed: " + filePath);
}
