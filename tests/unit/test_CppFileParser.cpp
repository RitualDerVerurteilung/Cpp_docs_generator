/**
 * Мини-программа: unit-тесты для CppFileParser
 *
 * Тестирует разбор C++ исходных файлов: обнаружение классов, функций,
 * методов и извлечение комментариев через стратегии Doxygen и TripleSlash.
 * Отдельно проверяется корректный разбор .cpp файлов (реализаций).
 */
#include <catch2/catch_test_macros.hpp>
#include "TestHelper.h"
#include "parser/CppFileParser.h"
#include "comment/DoxygenStrategy.h"
#include "comment/TripleSlashStrategy.h"
#include <memory>

using namespace TestHelper;

static std::shared_ptr<CppFileParser> makeDoxParser() {
    return std::make_shared<CppFileParser>(std::make_shared<DoxygenStrategy>());
}
static std::shared_ptr<CppFileParser> makeTripleParser() {
    return std::make_shared<CppFileParser>(std::make_shared<TripleSlashStrategy>());
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 1: Устойчивость к некорректным входным данным
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CppFileParser: устойчивость к некорректным данным", "[parser]") {
    SECTION("несуществующий файл не бросает исключений") {
        auto parser = makeDoxParser();
        ProjectModel m;
        REQUIRE_NOTHROW(parser->parse("/no/such/file.h", m));
    }

    SECTION("при несуществующем файле классы и функции не появляются") {
        auto parser = makeDoxParser();
        ProjectModel m;
        parser->parse("/no/such/file.h", m);
        for (const auto& f : m.files) {
            REQUIRE(f.classes.empty());
            REQUIRE(f.functions.empty());
        }
    }

    SECTION("пустой файл добавляется в модель без сущностей") {
        TempFile tf(".h", "");
        ProjectModel m;
        makeDoxParser()->parse(tf.path(), m);
        REQUIRE(m.files.size() == 1);
        REQUIRE(m.files[0].classes.empty());
        REQUIRE(m.files[0].functions.empty());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 2: Разбор класса с Doxygen-комментарием (заголовочный файл .h)
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CppFileParser (Doxygen): класс с комментарием распознаётся", "[parser]") {
    TempFile tf(".h", R"(
/**
 * @brief Класс-менеджер соединений.
 */
class ConnectionManager {
};
)");
    ProjectModel m;
    makeDoxParser()->parse(tf.path(), m);

    SECTION("найден ровно один класс") {
        REQUIRE(m.files[0].classes.size() == 1);
    }

    SECTION("имя класса определено верно") {
        REQUIRE(m.files[0].classes[0].name == "ConnectionManager");
    }

    SECTION("класс помечен как задокументированный") {
        REQUIRE(m.files[0].classes[0].documented == true);
    }

    SECTION("поле brief извлечено корректно") {
        REQUIRE(m.files[0].classes[0].brief == "Класс-менеджер соединений.");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 3: Разбор .cpp файла — реализации методов (ClassName::method)
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CppFileParser: разбор .cpp файла с реализациями методов", "[parser]") {
    SECTION("реализация метода ClassName::method распознаётся как функция") {
        TempFile tf(".cpp", R"(
/**
 * @brief Реализация открытия соединения.
 */
void ConnectionManager::open(const std::string& host) {
    // тело
}
)");
        ProjectModel m;
        makeDoxParser()->parse(tf.path(), m);
        REQUIRE(!m.files[0].functions.empty());
        REQUIRE(m.files[0].functions[0].name == "open");
        REQUIRE(m.files[0].functions[0].documented == true);
        REQUIRE(m.files[0].functions[0].brief == "Реализация открытия соединения.");
    }

    SECTION("несколько реализаций в одном .cpp найдены все") {
        TempFile tf(".cpp", R"(
/**
 * @brief Записать информационное сообщение.
 */
void Logger::info(const std::string& msg) {
    // ...
}

/**
 * @brief Записать сообщение об ошибке.
 */
void Logger::error(const std::string& msg) {
    // ...
}
)");
        ProjectModel m;
        makeDoxParser()->parse(tf.path(), m);
        REQUIRE(m.files[0].functions.size() == 2);

        bool hasInfo = false, hasError = false;
        for (const auto& fn : m.files[0].functions) {
            if (fn.name == "info")  hasInfo  = true;
            if (fn.name == "error") hasError = true;
        }
        REQUIRE(hasInfo);
        REQUIRE(hasError);
    }

    SECTION("реализация без doc-комментария помечается как undocumented") {
        TempFile tf(".cpp", R"(
void Logger::info(const std::string& msg) {
    // без комментария
}
)");
        ProjectModel m;
        makeDoxParser()->parse(tf.path(), m);
        REQUIRE(!m.files[0].functions.empty());
        REQUIRE(m.files[0].functions[0].name == "info");
        REQUIRE(m.files[0].functions[0].documented == false);
    }

    SECTION("переменные-объекты внутри тела не добавляются как функции") {
        TempFile tf(".cpp", R"(
void MyClass::doWork() {
    std::istringstream ss(rawText);
    std::string line;
    int result = compute(42);
}
)");
        ProjectModel m;
        makeDoxParser()->parse(tf.path(), m);
        // Только doWork должна быть в списке функций, не ss/line/result
        for (const auto& fn : m.files[0].functions) {
            REQUIRE(fn.name != "ss");
            REQUIRE(fn.name != "line");
            REQUIRE(fn.name != "result");
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 4: Свободные функции и TripleSlash
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("CppFileParser: свободные функции и TripleSlash", "[parser]") {
    SECTION("Doxygen: свободная функция с @brief распознаётся") {
        TempFile tf(".h", R"(
/**
 * @brief Вычислить факториал числа.
 */
int factorial(int n);
)");
        ProjectModel m;
        makeDoxParser()->parse(tf.path(), m);
        REQUIRE(!m.files[0].functions.empty());
        REQUIRE(m.files[0].functions[0].name == "factorial");
        REQUIRE(m.files[0].functions[0].documented == true);
        REQUIRE(m.files[0].functions[0].brief == "Вычислить факториал числа.");
    }

    SECTION("TripleSlash: функция с /// документируется") {
        TempFile tf(".h", R"(
/// Сложить два числа и вернуть результат
int add(int a, int b);
)");
        ProjectModel m;
        makeTripleParser()->parse(tf.path(), m);
        REQUIRE(!m.files[0].functions.empty());
        REQUIRE(m.files[0].functions[0].documented == true);
        REQUIRE(m.files[0].functions[0].brief.find("Сложить") != std::string::npos);
    }

    SECTION("несколько сущностей: 2 класса и 2 функции, разный уровень документации") {
        TempFile tf(".h", R"(
/** @brief Первый класс */
class Alpha {
};

/** @brief Второй класс */
class Beta {
};

/** @brief Первая функция */
void funcOne();

void funcTwo();
)");
        ProjectModel m;
        makeDoxParser()->parse(tf.path(), m);
        REQUIRE(m.files[0].classes.size() == 2);
        REQUIRE(m.files[0].functions.size() == 2);

        bool f1doc = false, f2doc = false;
        for (const auto& fn : m.files[0].functions) {
            if (fn.name == "funcOne") f1doc = fn.documented;
            if (fn.name == "funcTwo") f2doc = fn.documented;
        }
        REQUIRE(f1doc == true);
        REQUIRE(f2doc == false);
    }
}
