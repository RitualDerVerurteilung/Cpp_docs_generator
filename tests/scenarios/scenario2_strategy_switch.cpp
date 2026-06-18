/**
 * Сценарий 2: Переключение стратегии комментариев
 *
 * Один и тот же файл с комментариями разного стиля обрабатывается
 * двумя стратегиями. Проверяется, что каждая стратегия корректно
 * работает со своим форматом.
 */
#include <catch2/catch_test_macros.hpp>
#include "parser/CppFileParser.h"
#include "comment/DoxygenStrategy.h"
#include "comment/TripleSlashStrategy.h"
#include "model/ProjectModel.h"
#include <filesystem>
#include <fstream>
#include <memory>

namespace fs = std::filesystem;

static std::string makeTempFile(const std::string& content, const std::string& ext = ".h") {
    fs::path p = fs::temp_directory_path() /
                 ("docgen_s2_" + std::to_string(rand()) + ext);
    std::ofstream(p) << content;
    return p.string();
}

SCENARIO("Стратегия Doxygen разбирает /** */ комментарии", "[scenario2][doxygen]") {
    GIVEN("файл с Doxygen-комментариями") {
        std::string path = makeTempFile(R"(
/**
 * @brief Класс управления пользователями.
 */
class UserManager {
};

/**
 * @brief Найти пользователя по идентификатору.
 * @param id Идентификатор пользователя.
 * @return Указатель на пользователя или nullptr.
 */
User* findById(int id);
)");

        WHEN("применяется DoxygenStrategy") {
            CppFileParser parser(std::make_shared<DoxygenStrategy>());
            ProjectModel m;
            parser.parse(path, m);

            THEN("класс UserManager задокументирован") {
                REQUIRE(m.files[0].classes[0].name == "UserManager");
                REQUIRE(m.files[0].classes[0].documented == true);
            }

            THEN("brief класса извлечён корректно") {
                REQUIRE(m.files[0].classes[0].brief == "Класс управления пользователями.");
            }

            THEN("функция findById задокументирована") {
                REQUIRE(m.files[0].functions[0].name == "findById");
                REQUIRE(m.files[0].functions[0].documented == true);
            }

            THEN("brief функции содержит ключевое слово 'Найти'") {
                REQUIRE(m.files[0].functions[0].brief.find("Найти") != std::string::npos);
            }
        }
        fs::remove(path);
    }
}

SCENARIO("Стратегия TripleSlash разбирает /// комментарии", "[scenario2][triple]") {
    GIVEN("файл с triple-slash комментариями") {
        std::string path = makeTempFile(R"(
/// Класс конфигурации приложения
class AppConfig {
};

/// Загрузить конфигурацию из файла
/// Возвращает true при успехе, false при ошибке
bool loadConfig(const std::string& path);
)");

        WHEN("применяется TripleSlashStrategy") {
            CppFileParser parser(std::make_shared<TripleSlashStrategy>());
            ProjectModel m;
            parser.parse(path, m);

            THEN("класс AppConfig задокументирован") {
                REQUIRE(m.files[0].classes[0].name == "AppConfig");
                REQUIRE(m.files[0].classes[0].documented == true);
            }

            THEN("brief класса содержит слово 'конфигурации'") {
                REQUIRE(m.files[0].classes[0].brief.find("конфигурации") != std::string::npos);
            }

            THEN("функция loadConfig задокументирована") {
                REQUIRE(m.files[0].functions[0].name == "loadConfig");
                REQUIRE(m.files[0].functions[0].documented == true);
            }

            THEN("details функции содержат вторую строку комментария") {
                REQUIRE(m.files[0].functions[0].details.find("true") != std::string::npos);
            }
        }
        fs::remove(path);
    }
}

SCENARIO("Doxygen-стратегия не читает /// как свой формат", "[scenario2][cross]") {
    GIVEN("файл с /// комментариями, но применяется Doxygen-стратегия") {
        std::string path = makeTempFile(R"(
/// Это комментарий в стиле triple-slash
class Hidden {
};
)");

        WHEN("применяется DoxygenStrategy") {
            CppFileParser parser(std::make_shared<DoxygenStrategy>());
            ProjectModel m;
            THEN("приложение не выбрасывает исключений") {
                REQUIRE_NOTHROW(parser.parse(path, m));
            }
        }
        fs::remove(path);
    }
}
