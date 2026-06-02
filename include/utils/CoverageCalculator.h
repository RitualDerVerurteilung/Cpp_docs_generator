#pragma once
#include "model/ProjectModel.h"

/// @brief Результат расчёта покрытия документацией.
struct CoverageReport {
    int    totalClasses    = 0;
    int    docClasses      = 0;
    int    totalMethods    = 0;
    int    docMethods      = 0;
    int    totalFunctions  = 0;
    int    docFunctions    = 0;
    double overallPercent  = 0.0;
};

/**
 * @brief Утилита расчёта метрики покрытия кода документацией.
 *
 * Обходит всю модель проекта и подсчитывает, какой процент
 * сущностей имеют документирующий комментарий.
 */
class CoverageCalculator {
public:
    /**
     * @brief Посчитать покрытие для всей модели проекта.
     * @param model Заполненная модель проекта.
     * @return CoverageReport с детальными счётчиками и итоговым процентом.
     */
    static CoverageReport calculate(const ProjectModel& model);
};
