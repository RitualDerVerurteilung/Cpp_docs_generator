/**
 * Мини-программа: unit-тесты для CppParserFactory
 *
 * Тестирует создание парсеров по расширению файла (паттерн «Фабричный метод»).
 */
#include <catch2/catch_test_macros.hpp>
#include "parser/ParserFactory.h"
#include "comment/DoxygenStrategy.h"
#include "comment/TripleSlashStrategy.h"
#include <memory>

static std::shared_ptr<CppParserFactory> makeFactory() {
    return std::make_shared<CppParserFactory>(
        std::make_shared<DoxygenStrategy>()
    );
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 1: Поддерживаемые расширения файлов C++
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CppParserFactory: поддерживаемые расширения создают парсер", "[factory]") {
    auto f = makeFactory();

    SECTION(".cpp — парсер создаётся (не nullptr)") {
        REQUIRE(f->createParser(".cpp") != nullptr);
    }

    SECTION(".h — парсер создаётся (не nullptr)") {
        REQUIRE(f->createParser(".h") != nullptr);
    }

    SECTION(".hpp — парсер создаётся (не nullptr)") {
        REQUIRE(f->createParser(".hpp") != nullptr);
    }

    SECTION(".cxx — парсер создаётся (не nullptr)") {
        REQUIRE(f->createParser(".cxx") != nullptr);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 2: Неподдерживаемые расширения возвращают nullptr
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CppParserFactory: неподдерживаемые расширения возвращают nullptr", "[factory]") {
    auto f = makeFactory();

    SECTION(".py → nullptr") {
        REQUIRE(f->createParser(".py") == nullptr);
    }

    SECTION(".java → nullptr") {
        REQUIRE(f->createParser(".java") == nullptr);
    }

    SECTION("пустая строка → nullptr") {
        REQUIRE(f->createParser("") == nullptr);
    }

    SECTION(".txt → nullptr") {
        REQUIRE(f->createParser(".txt") == nullptr);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 3: Каждый вызов createParser возвращает новый (отдельный) объект
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CppParserFactory: каждый вызов возвращает новый экземпляр", "[factory]") {
    auto f = makeFactory();

    SECTION("два вызова .h дают различные указатели") {
        auto p1 = f->createParser(".h");
        auto p2 = f->createParser(".h");
        REQUIRE(p1 != nullptr);
        REQUIRE(p2 != nullptr);
        REQUIRE(p1.get() != p2.get());
    }

    SECTION("два вызова .cpp дают различные указатели") {
        auto p1 = f->createParser(".cpp");
        auto p2 = f->createParser(".cpp");
        REQUIRE(p1.get() != p2.get());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 4: Фабрика работает с разными стратегиями комментариев
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CppParserFactory: совместимость с разными стратегиями", "[factory]") {
    SECTION("конструктор с DoxygenStrategy не бросает исключений") {
        REQUIRE_NOTHROW(
            CppParserFactory(std::make_shared<DoxygenStrategy>())
        );
    }

    SECTION("конструктор с TripleSlashStrategy не бросает исключений") {
        REQUIRE_NOTHROW(
            CppParserFactory(std::make_shared<TripleSlashStrategy>())
        );
    }

    SECTION("с DoxygenStrategy парсер для .cpp не null") {
        CppParserFactory f1(std::make_shared<DoxygenStrategy>());
        REQUIRE(f1.createParser(".cpp") != nullptr);
    }

    SECTION("с TripleSlashStrategy парсер для .cpp не null") {
        CppParserFactory f2(std::make_shared<TripleSlashStrategy>());
        REQUIRE(f2.createParser(".cpp") != nullptr);
    }
}
