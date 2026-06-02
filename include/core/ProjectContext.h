#pragma once
#include "model/ProjectModel.h"
#include <string>
#include <vector>

/**
 * @brief Контекст выполнения — общее состояние, которое передаётся между командами.
 *
 * Хранит путь к проекту, директорию вывода, список найденных файлов
 * и заполненную модель данных.
 */
struct ProjectContext {
    std::string              projectRoot; ///< Корневая директория проекта
    std::string              outputDir;   ///< Директория для HTML-вывода
    std::vector<std::string> sourceFiles; ///< Файлы, найденные ScanCommand
    ProjectModel             model;       ///< Модель, заполненная ParseCommand
};
