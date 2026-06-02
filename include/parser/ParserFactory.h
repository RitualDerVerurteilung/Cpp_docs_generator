#pragma once
#include "IFileParser.h"
#include "comment/ICommentStrategy.h"
#include <memory>
#include <string>

/**
 * @brief Абстрактная фабрика парсеров файлов (паттерн «Фабричный метод»).
 *
 * Позволяет добавлять поддержку новых языков без изменения клиентского кода:
 * достаточно создать новую фабрику и новый парсер.
 */
class ParserFactory {
public:
    virtual ~ParserFactory() = default;

    /**
     * @brief Создать парсер для файла с заданным расширением.
     * @param extension Расширение файла, например ".cpp" или ".h".
     * @return unique_ptr на парсер или nullptr, если расширение не поддерживается.
     */
    virtual std::unique_ptr<IFileParser> createParser(const std::string& extension) = 0;
};

/**
 * @brief Конкретная фабрика парсеров для языка C++.
 *
 * Создаёт CppFileParser для расширений .cpp, .h, .hpp.
 * Использует переданную стратегию разбора комментариев.
 */
class CppParserFactory : public ParserFactory {
public:
    /**
     * @brief Создать фабрику с заданной стратегией комментариев.
     * @param strategy Стратегия, которую получат все созданные парсеры.
     */
    explicit CppParserFactory(std::shared_ptr<ICommentStrategy> strategy);

    std::unique_ptr<IFileParser> createParser(const std::string& extension) override;

private:
    std::shared_ptr<ICommentStrategy> m_strategy;
};
