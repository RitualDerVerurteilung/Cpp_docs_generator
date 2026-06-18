/**
 * Мини-программа: unit-тесты для DoxygenStrategy
 *
 * Тестирует стратегию разбора /** ... *\/ комментариев в стиле Doxygen/Javadoc.
 * Каждый TEST_CASE покрывает отдельный аспект функциональности.
 */
#include <catch2/catch_test_macros.hpp>
#include "comment/DoxygenStrategy.h"

// ─────────────────────────────────────────────────────────────────────────────
// Тест 1: Простой однострочный комментарий
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("DoxygenStrategy: простой однострочный комментарий", "[doxygen]") {
    DoxygenStrategy s;

    SECTION("brief заполняется первой непустой строкой") {
        ParsedComment r = s.extract("Краткое описание функции");
        REQUIRE(r.valid == true);
        REQUIRE(r.brief == "Краткое описание функции");
        REQUIRE(r.details.empty());
    }

    SECTION("ведущие и завершающие пробелы обрезаются") {
        ParsedComment r = s.extract("   Описание с пробелами   ");
        REQUIRE(r.brief == "Описание с пробелами");
    }

    SECTION("звёздочки в начале строк удаляются") {
        ParsedComment r = s.extract("* Строка со звёздочкой");
        REQUIRE(r.brief == "Строка со звёздочкой");
    }

    SECTION("пустой текст возвращает невалидный результат") {
        ParsedComment r = s.extract("   \n   \n   ");
        REQUIRE(r.valid == false);
        REQUIRE(r.brief.empty());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 2: Многострочный комментарий — brief и details
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("DoxygenStrategy: многострочный комментарий", "[doxygen]") {
    DoxygenStrategy s;

    SECTION("первая строка попадает в brief, остальные — в details") {
        ParsedComment r = s.extract("Краткое описание\n* Подробное описание\n* Ещё подробности");
        REQUIRE(r.brief   == "Краткое описание");
        REQUIRE(r.details.find("Подробное описание") != std::string::npos);
        REQUIRE(r.details.find("Ещё подробности")    != std::string::npos);
    }

    SECTION("пустые строки между секциями не нарушают разбор") {
        ParsedComment r = s.extract("Brief\n\n\nDetails");
        REQUIRE(r.brief == "Brief");
        REQUIRE(r.details.find("Details") != std::string::npos);
    }

    SECTION("единственная непустая строка — details пустой") {
        ParsedComment r = s.extract("\n\nЕдинственная строка\n\n");
        REQUIRE(r.brief   == "Единственная строка");
        REQUIRE(r.details.empty());
    }

    SECTION("несколько строк корректно объединяются в details") {
        ParsedComment r = s.extract("Brief\nLine1\nLine2\nLine3");
        REQUIRE(r.brief == "Brief");
        REQUIRE(r.details.find("Line1") != std::string::npos);
        REQUIRE(r.details.find("Line2") != std::string::npos);
        REQUIRE(r.details.find("Line3") != std::string::npos);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 3: Теги @brief / @details / \brief
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("DoxygenStrategy: обработка тегов @brief и @details", "[doxygen]") {
    DoxygenStrategy s;

    SECTION("@brief задаёт поле brief явно") {
        ParsedComment r = s.extract("@brief Явное краткое описание");
        REQUIRE(r.brief == "Явное краткое описание");
        REQUIRE(r.valid == true);
    }

    SECTION("\\brief (backslash-вариант) также распознаётся") {
        ParsedComment r = s.extract("\\brief Описание через backslash");
        REQUIRE(r.brief == "Описание через backslash");
    }

    SECTION("@brief и @details разделяются корректно") {
        ParsedComment r = s.extract("@brief Краткое\n@details Подробное");
        REQUIRE(r.brief   == "Краткое");
        REQUIRE(r.details.find("Подробное") != std::string::npos);
    }

    SECTION("@param попадает в секцию details") {
        ParsedComment r = s.extract("@brief Функция\n@param x Параметр x");
        REQUIRE(r.brief == "Функция");
        REQUIRE(r.details.find("@param x") != std::string::npos);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 4: Специальные и граничные случаи
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("DoxygenStrategy: специальные и граничные случаи", "[doxygen]") {
    DoxygenStrategy s;

    SECTION("@return попадает в details") {
        ParsedComment r = s.extract("@brief foo\n@return int значение");
        REQUIRE(r.details.find("@return") != std::string::npos);
    }

    SECTION("только пробелы и звёздочки → невалидный результат") {
        ParsedComment r = s.extract("* \n * \n * ");
        REQUIRE(r.valid == false);
    }

    SECTION("реальный блок /** ... */ (без обрамления) разбирается верно") {
        std::string raw = "* @brief Вычислить сумму.\n"
                          "* @param a Первое слагаемое.\n"
                          "* @param b Второе слагаемое.\n"
                          "* @return Сумма a и b.";
        ParsedComment r = s.extract(raw);
        REQUIRE(r.brief == "Вычислить сумму.");
        REQUIRE(r.valid == true);
    }

    SECTION("повторный вызов extract возвращает независимые результаты") {
        ParsedComment r1 = s.extract("First");
        ParsedComment r2 = s.extract("Second");
        REQUIRE(r1.brief == "First");
        REQUIRE(r2.brief == "Second");
    }
}
