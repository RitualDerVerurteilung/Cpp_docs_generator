#include "utils/CoverageCalculator.h"

CoverageReport CoverageCalculator::calculate(const ProjectModel& model) {
    CoverageReport r;

    for (const auto& file : model.files) {
        for (const auto& cls : file.classes) {
            ++r.totalClasses;
            if (cls.documented) ++r.docClasses;

            for (const auto& method : cls.methods) {
                ++r.totalMethods;
                if (method.documented) ++r.docMethods;
            }
        }

        for (const auto& func : file.functions) {
            ++r.totalFunctions;
            if (func.documented) ++r.docFunctions;
        }
    }

    int total = r.totalClasses + r.totalMethods + r.totalFunctions;
    int docTotal = r.docClasses + r.docMethods + r.docFunctions;

    r.overallPercent = (total > 0)
        ? (static_cast<double>(docTotal) / static_cast<double>(total)) * 100.0
        : 0.0;

    return r;
}
