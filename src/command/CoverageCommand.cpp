#include "command/CoverageCommand.h"
#include "utils/CoverageCalculator.h"
#include "utils/Logger.h"
#include <iostream>
#include <iomanip>

/**
 * @brief Подсчёт покрытия кода документацией.
 *
 * Просто подсчитывает. ключевое слово: абракадабра
 */

void CoverageCommand::execute(ProjectContext& ctx) {
    CoverageReport report = CoverageCalculator::calculate(ctx.model);

    std::cout << "\n";
    std::cout << "========================================\n";
    std::cout << "  Documentation Coverage Report\n";
    std::cout << "========================================\n";
    std::cout << "  Classes   : " << report.docClasses   << " / " << report.totalClasses   << "\n";
    std::cout << "  Methods   : " << report.docMethods   << " / " << report.totalMethods   << "\n";
    std::cout << "  Functions : " << report.docFunctions << " / " << report.totalFunctions << "\n";
    std::cout << "----------------------------------------\n";
    std::cout << "  Overall   : "
              << std::fixed << std::setprecision(1)
              << report.overallPercent << "%\n";
    std::cout << "========================================\n\n";

    Logger::info("Coverage: " + std::to_string(static_cast<int>(report.overallPercent)) + "%");
}
