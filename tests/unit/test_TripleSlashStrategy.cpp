/**
 * Мини-программа: unit-тесты для TripleSlashStrategy
 *
 * Тестирует стратегию разбора /// комментариев.
 */
#include <catch2/catch_test_macros.hpp>
#include "comment/TripleSlashStrategy.h"

// ─────────────────────────────────────────────────────────────────────────────
// Тест 1: Одиночная строка
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("TripleSlashStrategy: одиночная строка", "[triple]") {
    TripleSlashStrategy s;

    SECTION("одна строка становится brief") {
        ParsedComment r = s.extract("Описание функции");
        REQUIRE(r.valid == true);
        REQUIRE(r.brief == "Описание функции");
        REQUIRE(r.details.empty());
    }

    SECTION("ведущие пробелы обрезаются") {
        ParsedComment r = s.extract("   Описание с отступом");
        REQUIRE(r.brief == "Описание с отступом");
    }

    SECTION("завершающие пробелы обрезаются") {
        ParsedComment r = s.extract("Описание   ");
        REQUIRE(r.brief == "Описание");
    }

    SECTION("пустая строка возвращает невалидный результат") {
        ParsedComment r = s.extract("");
        REQUIRE(r.valid == false);
        REQUIRE(r.brief.empty());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 2: Несколько строк — brief и details
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("TripleSlashStrategy: несколько строк", "[triple]") {
    TripleSlashStrategy s;

    SECTION("первая строка — brief, вторая — details") {
        ParsedComment r = s.extract("Краткое\nПодробное");
        REQUIRE(r.brief   == "Краткое");
        REQUIRE(r.details == "Подробное");
    }

    SECTION("три строки: brief плюс две строки details объединяются") {
        ParsedComment r = s.extract("Brief\nDetail1\nDetail2");
        REQUIRE(r.brief == "Brief");
        REQUIRE(r.details.find("Detail1") != std::string::npos);
        REQUIRE(r.details.find("Detail2") != std::string::npos);
    }

    SECTION("пустые строки в середине не нарушают разбор") {
        ParsedComment r = s.extract("Brief\n\n\nDetails");
        REQUIRE(r.brief == "Brief");
        REQUIRE(r.details.find("Details") != std::string::npos);
    }

    SECTION("только пустые строки → невалидный результат") {
        ParsedComment r = s.extract("\n\n\n");
        REQUIRE(r.valid == false);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 3: Отличие от DoxygenStrategy — @ не интерпретируется как тег
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("TripleSlashStrategy: символ @ не является специальным тегом", "[triple]") {
    TripleSlashStrategy s;

    SECTION("@brief — просто текст brief, без специальной обработки") {
        ParsedComment r = s.extract("@brief Описание");
        REQUIRE(r.brief.find("Описание") != std::string::npos);
        REQUIRE(r.valid == true);
    }

    SECTION("строки с @ не вызывают ошибок") {
        ParsedComment r = s.extract("@param x Параметр\n@return Результат");
        REQUIRE(r.valid == true);
    }

    SECTION("специальные символы шаблонов C++ не ломают разбор") {
        ParsedComment r = s.extract("Функция <T> & operator=(const T*)");
        REQUIRE(r.valid == true);
        REQUIRE(r.brief.find("operator") != std::string::npos);
    }

    SECTION("повторный вызов возвращает независимые результаты") {
        ParsedComment r1 = s.extract("First call");
        ParsedComment r2 = s.extract("Second call");
        REQUIRE(r1.brief == "First call");
        REQUIRE(r2.brief == "Second call");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 4: Граничные случаи и нестандартный ввод
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("TripleSlashStrategy: граничные случаи", "[triple]") {
    TripleSlashStrategy s;

    SECTION("строка только из пробелов → невалидный результат") {
        ParsedComment r = s.extract("   \n   ");
        REQUIRE(r.valid == false);
    }

    SECTION("очень длинная строка обрабатывается без ошибок") {
        std::string big(10000, 'A');
        ParsedComment r = s.extract(big);
        REQUIRE(r.valid == true);
        REQUIRE(r.brief.size() == 10000);
    }

    SECTION("строка с переводами каретки (\\r\\n) не ломает разбор") {
        ParsedComment r = s.extract("Brief\r\nDetails");
        REQUIRE(r.valid == true);
    }

    SECTION("юникодный текст UTF-8 проходит без повреждений") {
        ParsedComment r = s.extract("Функция вычисления суммы");
        REQUIRE(r.brief == "Функция вычисления суммы");
    }
}
