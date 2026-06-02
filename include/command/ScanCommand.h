#pragma once
#include "ICommand.h"

/**
 * @brief Команда сканирования файловой системы.
 *
 * Рекурсивно обходит директорию projectRoot и собирает пути
 * ко всем файлам с поддерживаемыми расширениями (.cpp, .h, .hpp).
 */
class ScanCommand : public ICommand {
public:
    void execute(ProjectContext& ctx) override;
};
