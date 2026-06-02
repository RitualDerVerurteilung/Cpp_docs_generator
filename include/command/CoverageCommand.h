#pragma once
#include "ICommand.h"

/**
 * @brief Команда расчёта метрики покрытия кода документацией.
 *
 * Считает, какой процент классов и функций имеют документирующие комментарии,
 * и выводит результат в консоль.
 */
class CoverageCommand : public ICommand {
public:
    void execute(ProjectContext& ctx) override;
};
