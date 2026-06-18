#include "comment/DoxygenStrategy.h"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <vector>

namespace {
    // Убрать ведущие пробелы/табы и одиночный '*'
    std::string stripLeadingStar(const std::string& line) {
        size_t i = 0;
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
        if (i < line.size() && line[i] == '*') {
            ++i;
            if (i < line.size() && line[i] == ' ') ++i;
        }
        return line.substr(i);
    }

    std::string trimStr(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    // Убрать тег @brief, @details и т.п. из строки
    std::string stripTag(const std::string& line) {
        if (!line.empty() && (line[0] == '@' || line[0] == '\\')) {
            size_t sp = line.find(' ');
            if (sp != std::string::npos)
                return trimStr(line.substr(sp + 1));
            return "";
        }
        return line;
    }

    bool startsWithTag(const std::string& line, const std::string& tag) {
        if (line.size() < tag.size() + 1) return false;
        return (line[0] == '@' || line[0] == '\\') &&
               line.substr(1, tag.size()) == tag &&
               (line.size() == tag.size() + 1 || line[tag.size() + 1] == ' ');
    }
}

/**
 * @brief Абракадабра.
 * @details маааааааааааааааааааагия
 */
ParsedComment DoxygenStrategy::extract(const std::string& rawText) const {
    ParsedComment result;
    std::istringstream ss(rawText);
    std::string line;
    std::vector<std::string> cleanLines;

    while (std::getline(ss, line)) {
        cleanLines.push_back(stripLeadingStar(line));
    }

    bool briefSet = false;
    for (const auto& cl : cleanLines) {
        std::string t = trimStr(cl);
        if (t.empty()) continue;

        if (startsWithTag(t, "brief")) {
            result.brief = stripTag(t);
            briefSet = true;
        } else if (startsWithTag(t, "details")) {
            if (!result.details.empty()) result.details += ' ';
            result.details += stripTag(t);
        } else if (startsWithTag(t, "param") ||
                   startsWithTag(t, "return") ||
                   startsWithTag(t, "throws") ||
                   startsWithTag(t, "note")) {
            // Специальные теги добавляем в details
            if (!result.details.empty()) result.details += ' ';
            result.details += t;
        } else {
            // Обычный текст: первая непустая строка → brief, остальные → details
            if (!briefSet) {
                result.brief = t;
                briefSet = true;
            } else {
                if (!result.details.empty()) result.details += ' ';
                result.details += t;
            }
        }
    }

    result.valid = !result.brief.empty();
    return result;
}
