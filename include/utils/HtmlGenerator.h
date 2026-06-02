#pragma once
#include "model/ProjectModel.h"
#include <string>

/**
 * @brief Генератор HTML-документации.
 *
 * Принимает заполненную ProjectModel и записывает единый index.html
 * с навигационной боковой панелью, описанием классов и функций,
 * а также встроенной метрикой покрытия.
 */
class HtmlGenerator {
public:
    /**
     * @brief Генерировать HTML-файл по модели проекта.
     * @param model      Заполненная модель.
     * @param outputPath Путь к выходному файлу (например, "docs/index.html").
     */
    static void generate(const ProjectModel& model, const std::string& outputPath);

private:
    static std::string escapeHtml(const std::string& text);
    static std::string makeAnchor(const std::string& filename, const std::string& name);
};
