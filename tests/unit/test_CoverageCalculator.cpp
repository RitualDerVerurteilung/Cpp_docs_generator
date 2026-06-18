/**
 * Мини-программа: unit-тесты для CoverageCalculator
 *
 * Тестирует расчёт метрики покрытия документацией для различных
 * комбинаций задокументированных и незадокументированных сущностей.
 */
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "TestHelper.h"
#include "utils/CoverageCalculator.h"

using namespace TestHelper;
using Catch::Approx;

// ─────────────────────────────────────────────────────────────────────────────
// Тест 1: Пустая модель
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CoverageCalculator: пустая модель", "[coverage]") {
    ProjectModel m;
    CoverageReport r = CoverageCalculator::calculate(m);

    SECTION("отсутствие файлов — все счётчики равны нулю") {
        REQUIRE(r.totalClasses   == 0);
        REQUIRE(r.totalMethods   == 0);
        REQUIRE(r.totalFunctions == 0);
    }

    SECTION("отсутствие файлов — покрытие 0%") {
        REQUIRE(r.overallPercent == Approx(0.0));
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 2: Полное покрытие (100%)
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CoverageCalculator: 100% покрытие", "[coverage]") {
    ProjectModel m;
    FileNode f = makeFileNode("a.h");
    f.classes.push_back(makeClass("Foo", true, "Brief"));
    f.functions.push_back(makeFunc("bar", true));
    m.addFile(f);
    CoverageReport r = CoverageCalculator::calculate(m);

    SECTION("все элементы задокументированы — итог 100%") {
        REQUIRE(r.overallPercent == Approx(100.0));
    }

    SECTION("количество задокументированных классов равно общему") {
        REQUIRE(r.docClasses == r.totalClasses);
    }

    SECTION("количество задокументированных функций равно общему") {
        REQUIRE(r.docFunctions == r.totalFunctions);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 3: Нулевое покрытие (0%) и частичное покрытие
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CoverageCalculator: 0% и частичное покрытие", "[coverage]") {
    SECTION("ни один элемент не задокументирован — покрытие 0%") {
        ProjectModel m;
        FileNode f = makeFileNode("a.h");
        f.classes.push_back(makeClass("Foo", false, ""));
        f.functions.push_back(makeFunc("bar", false));
        m.addFile(f);
        CoverageReport r = CoverageCalculator::calculate(m);
        REQUIRE(r.overallPercent == Approx(0.0));
        REQUIRE(r.docClasses   == 0);
        REQUIRE(r.docFunctions == 0);
    }

    SECTION("два класса, один задокументирован — 50%") {
        ProjectModel m;
        FileNode f = makeFileNode("a.h");
        f.classes.push_back(makeClass("Foo", true));
        f.classes.push_back(makeClass("Bar", false));
        m.addFile(f);
        CoverageReport r = CoverageCalculator::calculate(m);
        REQUIRE(r.totalClasses   == 2);
        REQUIRE(r.docClasses     == 1);
        REQUIRE(r.overallPercent == Approx(50.0));
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 4: Методы класса и суммирование по нескольким файлам
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CoverageCalculator: методы класса и суммирование файлов", "[coverage]") {
    SECTION("методы класса учитываются отдельно от классов") {
        ProjectModel m;
        FileNode f = makeFileNode("a.h");
        ClassNode cls = makeClass("Cls", true);
        cls.methods.push_back(makeFunc("m1", true));
        cls.methods.push_back(makeFunc("m2", false));
        cls.methods.push_back(makeFunc("m3", true));
        f.classes.push_back(cls);
        m.addFile(f);
        CoverageReport r = CoverageCalculator::calculate(m);
        REQUIRE(r.totalMethods == 3);
        REQUIRE(r.docMethods   == 2);
        // (1 класс + 2 метода) / (1 + 3) = 75%
        REQUIRE(r.overallPercent == Approx(75.0));
    }

    SECTION("несколько файлов суммируются корректно — 50% из 4 функций") {
        ProjectModel m;
        FileNode f1 = makeFileNode("a.h");
        f1.functions.push_back(makeFunc("f1", true));
        f1.functions.push_back(makeFunc("f2", true));
        FileNode f2 = makeFileNode("b.h");
        f2.functions.push_back(makeFunc("f3", false));
        f2.functions.push_back(makeFunc("f4", false));
        m.addFile(f1);
        m.addFile(f2);
        CoverageReport r = CoverageCalculator::calculate(m);
        REQUIRE(r.totalFunctions == 4);
        REQUIRE(r.docFunctions   == 2);
        REQUIRE(r.overallPercent == Approx(50.0));
    }
}
