#include "parser/ParserFactory.h"
#include "parser/CppFileParser.h"

CppParserFactory::CppParserFactory(std::shared_ptr<ICommentStrategy> strategy)
    : m_strategy(std::move(strategy)) {}

std::unique_ptr<IFileParser> CppParserFactory::createParser(const std::string& extension) {
    if (extension == ".cpp" || extension == ".h" || extension == ".hpp" ||
        extension == ".cxx" || extension == ".cc") {
        // Стратегия — stateless, безопасно использовать shared_ptr
        return std::make_unique<CppFileParser>(m_strategy);
    }
    return nullptr; // Расширение не поддерживается данной фабрикой
}
