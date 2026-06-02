#include "comment/TripleSlashStrategy.h"
#include <sstream>

namespace {
    std::string trimStr(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }
}

ParsedComment TripleSlashStrategy::extract(const std::string& rawText) const {
    ParsedComment result;
    std::istringstream ss(rawText);
    std::string line;
    bool briefSet = false;

    while (std::getline(ss, line)) {
        std::string t = trimStr(line);
        if (t.empty()) continue;

        if (!briefSet) {
            result.brief = t;
            briefSet = true;
        } else {
            if (!result.details.empty()) result.details += ' ';
            result.details += t;
        }
    }

    result.valid = !result.brief.empty();
    return result;
}
