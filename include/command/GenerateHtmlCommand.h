#pragma once
#include "ICommand.h"

/**
 * @brief Команда генерации HTML-документации.
 *
 * Читает заполненную ctx.model и создаёт index.html в ctx.outputDir.
 */
class GenerateHtmlCommand : public ICommand {
public:
    void execute(ProjectContext& ctx) override;
};
