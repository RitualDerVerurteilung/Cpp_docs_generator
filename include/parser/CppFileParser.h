#pragma once
#include "IFileParser.h"
#include "comment/ICommentStrategy.h"
#include <memory>

/**
 * @brief Парсер файлов C++ (.cpp, .h, .hpp).
 *
 * Использует стратегию (ICommentStrategy) для извлечения документации
 * из найденных комментариев, затем связывает её с объявлениями классов
 * и функций.
 */
class CppFileParser : public IFileParser {
public:
    /**
     * @brief Создать парсер с заданной стратегией комментариев.
     * @param strategy Стратегия разбора (Doxygen, TripleSlash и т.д.)
     */
    explicit CppFileParser(std::shared_ptr<ICommentStrategy> strategy);

    void parse(const std::string& filePath, ProjectModel& model) override;

private:
    std::shared_ptr<ICommentStrategy> m_strategy;
};
