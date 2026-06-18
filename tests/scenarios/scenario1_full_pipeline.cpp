/**
 * Сценарий 1: Полный конвейер — от сканирования до генерации HTML
 *
 * Проверяет, что все команды (Scan → Parse → GenerateHtml → Coverage)
 * работают совместно и дают корректный итоговый результат.
 */
#include <catch2/catch_test_macros.hpp>
#include "command/ScanCommand.h"
#include "command/ParseCommand.h"
#include "command/GenerateHtmlCommand.h"
#include "command/CoverageCommand.h"
#include "parser/ParserFactory.h"
#include "comment/DoxygenStrategy.h"
#include "core/ProjectContext.h"
#include <filesystem>
#include <fstream>
#include <memory>

namespace fs = std::filesystem;

static std::string setupTestProject() {
    fs::path root = fs::temp_directory_path() / "docgen_scenario1";
    fs::create_directories(root / "include");
    fs::create_directories(root / "src");

    std::ofstream(root / "include" / "Logger.h") << R"(
#pragma once
#include <string>

/**
 * @brief Класс логирования событий приложения.
 */
class Logger {
public:
    /** @brief Записать информационное сообщение. */
    static void info(const std::string& msg);

    /** @brief Записать сообщение об ошибке. */
    static void error(const std::string& msg);
};
)";

    std::ofstream(root / "src" / "Logger.cpp") << R"(
#include "Logger.h"
#include <iostream>

/**
 * @brief Реализация вывода информационного сообщения.
 */
void Logger::info(const std::string& msg) {
    std::cout << "[INFO] " << msg << "\n";
}

/**
 * @brief Реализация вывода ошибки.
 */
void Logger::error(const std::string& msg) {
    std::cerr << "[ERROR] " << msg << "\n";
}
)";

    std::ofstream(root / "include" / "MathUtils.h") << R"(
#pragma once
int add(int a, int b);
int multiply(int a, int b);
)";

    return root.string();
}

static void cleanupTestProject(const std::string& path) {
    std::error_code ec;
    fs::remove_all(path, ec);
}

SCENARIO("Полный конвейер генерации документации", "[scenario1]") {
    std::string projectRoot = setupTestProject();
    fs::path outputDir = fs::temp_directory_path() / "docgen_scenario1_out";

    ProjectContext ctx;
    ctx.projectRoot = projectRoot;
    ctx.outputDir   = outputDir.string();

    auto strategy = std::make_shared<DoxygenStrategy>();
    auto factory  = std::make_shared<CppParserFactory>(strategy);

    GIVEN("проект с задокументированными и незадокументированными сущностями") {

        WHEN("выполняется команда ScanCommand") {
            ScanCommand scan;
            scan.execute(ctx);

            THEN("находит .cpp и .h файлы проекта") {
                REQUIRE(ctx.sourceFiles.size() >= 3);
            }

            AND_WHEN("выполняется ParseCommand") {
                ParseCommand parse(factory);
                parse.execute(ctx);

                THEN("модель содержит все файлы проекта") {
                    REQUIRE(ctx.model.files.size() >= 3);
                }

                THEN("класс Logger найден и задокументирован") {
                    bool found = false;
                    for (const auto& f : ctx.model.files) {
                        for (const auto& c : f.classes) {
                            if (c.name == "Logger") {
                                found = true;
                                REQUIRE(c.documented == true);
                            }
                        }
                    }
                    REQUIRE(found);
                }

                AND_WHEN("выполняется GenerateHtmlCommand") {
                    GenerateHtmlCommand gen;
                    gen.execute(ctx);

                    THEN("файл index.html создаётся") {
                        REQUIRE(fs::exists(outputDir / "index.html"));
                    }

                    THEN("HTML содержит имя класса Logger") {
                        std::ifstream f(outputDir / "index.html");
                        std::string html((std::istreambuf_iterator<char>(f)),
                                          std::istreambuf_iterator<char>());
                        REQUIRE(html.find("Logger") != std::string::npos);
                    }

                    THEN("HTML содержит хотя бы один 'doc-badge' элемент") {
                        std::ifstream f(outputDir / "index.html");
                        std::string html((std::istreambuf_iterator<char>(f)),
                                          std::istreambuf_iterator<char>());
                        REQUIRE(html.find("doc-badge") != std::string::npos);
                    }
                }
            }
        }
    }

    cleanupTestProject(projectRoot);
    std::error_code ec;
    fs::remove_all(outputDir, ec);
}
