#pragma once
#include <string>

/// @brief Результат разбора документирующего комментария.
struct ParsedComment {
    std::string brief;    ///< Первая (краткая) строка
    std::string details;  ///< Остальной текст
    bool valid = false;   ///< true, если комментарий не пустой
};

/**
 * @brief Стратегия извлечения документации из комментария.
 *
 * Позволяет поддерживать разные форматы (Doxygen/Javadoc, triple-slash и др.)
 * без изменения парсера файлов.
 */
class ICommentStrategy {
public:
    virtual ~ICommentStrategy() = default;

    /**
     * @brief Извлечь структурированную документацию из сырого текста комментария.
     * @param rawText  Текст комментария без синтаксического обрамления.
     * @return ParsedComment с заполненными полями brief/details.
     */
    virtual ParsedComment extract(const std::string& rawText) const = 0;
};
