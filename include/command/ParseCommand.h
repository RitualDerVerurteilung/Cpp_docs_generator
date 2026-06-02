#pragma once
#include "ICommand.h"
#include "parser/ParserFactory.h"
#include <memory>

/**
 * @brief Команда разбора исходных файлов.
 *
 * Использует фабрику для создания подходящего парсера под каждый файл
 * из ctx.sourceFiles и заполняет ctx.model.
 */
class ParseCommand : public ICommand {
public:
    /**
     * @brief Создать команду с заданной фабрикой парсеров.
     * @param factory Фабрика, поставляющая нужные парсеры.
     */
    explicit ParseCommand(std::shared_ptr<ParserFactory> factory);

    void execute(ProjectContext& ctx) override;

private:
    std::shared_ptr<ParserFactory> m_factory;
};
