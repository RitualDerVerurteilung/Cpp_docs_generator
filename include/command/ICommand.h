#pragma once
#include "core/ProjectContext.h"

/**
 * @brief Интерфейс команды (паттерн «Команда»).
 *
 * Каждый этап работы приложения инкапсулирован в отдельном классе-команде.
 * Это упрощает добавление новых шагов и облегчает тестирование каждого из них.
 */
class ICommand {
public:
    virtual ~ICommand() = default;

    /**
     * @brief Выполнить команду, изменив или прочитав контекст.
     * @param ctx Общий контекст выполнения.
     */
    virtual void execute(ProjectContext& ctx) = 0;
};
