/**
 * Сценарий 3: Метрика покрытия кода документацией
 *
 * Проверяет, что покрытие корректно рассчитывается для разных
 * комбинаций задокументированных/незадокументированных сущностей.
 */
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "utils/CoverageCalculator.h"
#include "model/ProjectModel.h"

using Catch::Approx;

static ClassNode cls(bool doc) {
    ClassNode c; c.name = "C"; c.documented = doc; return c;
}
static FunctionNode fn(bool doc) {
    FunctionNode f; f.name = "f"; f.documented = doc; return f;
}

SCENARIO("Покрытие рассчитывается по всем сущностям проекта", "[scenario3]") {

    GIVEN("модель с несколькими файлами разной степени документированности") {

        ProjectModel model;

        // Файл 1: полностью задокументирован
        {
            FileNode f; f.name = "full.h";
            ClassNode c = cls(true);
            c.methods.push_back(fn(true));
            c.methods.push_back(fn(true));
            f.classes.push_back(c);
            f.functions.push_back(fn(true));
            model.addFile(f);
        }

        // Файл 2: ничего не задокументировано
        {
            FileNode f; f.name = "empty.h";
            f.classes.push_back(cls(false));
            f.functions.push_back(fn(false));
            f.functions.push_back(fn(false));
            model.addFile(f);
        }

        // Файл 3: частично задокументирован
        {
            FileNode f; f.name = "partial.h";
            f.classes.push_back(cls(true));
            f.classes.push_back(cls(false));
            model.addFile(f);
        }

        WHEN("вызывается CoverageCalculator::calculate") {
            CoverageReport report = CoverageCalculator::calculate(model);

            THEN("totalClasses = 4 (1+1+2)") {
                REQUIRE(report.totalClasses == 4);
            }

            THEN("docClasses = 2") {
                REQUIRE(report.docClasses == 2);
            }

            THEN("totalMethods = 2") {
                REQUIRE(report.totalMethods == 2);
            }

            THEN("docMethods = 2") {
                REQUIRE(report.docMethods == 2);
            }

            THEN("totalFunctions = 3 (1 + 2)") {
                REQUIRE(report.totalFunctions == 3);
            }

            THEN("docFunctions = 1 (только из full)") {
                REQUIRE(report.docFunctions == 1);
            }

            THEN("итоговый процент: 5/9 ≈ 55.6%") {
                REQUIRE(report.overallPercent == Approx(55.55).epsilon(0.01));
            }
        }
    }

    GIVEN("проект только с классами (без функций и методов)") {
        ProjectModel model;
        FileNode f; f.name = "classes_only.h";
        f.classes.push_back(cls(true));
        f.classes.push_back(cls(true));
        f.classes.push_back(cls(false));
        model.addFile(f);

        WHEN("рассчитывается покрытие") {
            CoverageReport report = CoverageCalculator::calculate(model);

            THEN("покрытие по классам — 2/3 ≈ 66.7%") {
                REQUIRE(report.totalClasses   == 3);
                REQUIRE(report.docClasses     == 2);
                REQUIRE(report.overallPercent == Approx(66.67).epsilon(0.01));
            }
        }
    }

    GIVEN("полностью незадокументированный проект") {
        ProjectModel model;
        FileNode f; f.name = "nodoc.h";
        for (int i = 0; i < 5; ++i) f.functions.push_back(fn(false));
        model.addFile(f);

        WHEN("рассчитывается покрытие") {
            CoverageReport report = CoverageCalculator::calculate(model);

            THEN("покрытие 0%") {
                REQUIRE(report.overallPercent == Approx(0.0));
            }
        }
    }
}
