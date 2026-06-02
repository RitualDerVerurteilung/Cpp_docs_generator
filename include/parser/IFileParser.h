#pragma once
#include "model/ProjectModel.h"
#include <string>

/**
 * @brief Интерфейс парсера исходного файла.
 *
 * Каждая конкретная реализация обрабатывает файлы определённого языка
 * и добавляет найденные сущности в ProjectModel.
 */
class IFileParser {
public:
    virtual ~IFileParser() = default;

    /**
     * @brief Разобрать файл и добавить результаты в модель.
     * @param filePath Абсолютный путь к файлу.
     * @param model    Модель проекта, куда добавляются данные.
     */
    virtual void parse(const std::string& filePath, ProjectModel& model) = 0;
};
