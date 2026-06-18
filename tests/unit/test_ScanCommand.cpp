/**
 * Мини-программа: unit-тесты для ScanCommand
 *
 * Тестирует рекурсивный обход файловой системы и фильтрацию
 * файлов по расширению (.cpp, .h, .hpp).
 */
#include <catch2/catch_test_macros.hpp>
#include "TestHelper.h"
#include "command/ScanCommand.h"
#include <algorithm>
#include <filesystem>
#include <fstream>

using namespace TestHelper;

// ─────────────────────────────────────────────────────────────────────────────
// Тест 1: Несуществующий путь и пустая директория
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("ScanCommand: некорректный и пустой пути", "[scan]") {
    ScanCommand cmd;

    SECTION("несуществующий путь не бросает исключений") {
        ProjectContext ctx;
        ctx.projectRoot = "/this/path/does/not/exist";
        REQUIRE_NOTHROW(cmd.execute(ctx));
    }

    SECTION("при несуществующем пути список файлов пуст") {
        ProjectContext ctx;
        ctx.projectRoot = "/this/path/does/not/exist";
        cmd.execute(ctx);
        REQUIRE(ctx.sourceFiles.empty());
    }

    SECTION("пустая директория не даёт файлов") {
        TempDir dir;
        ProjectContext ctx;
        ctx.projectRoot = dir.path();
        cmd.execute(ctx);
        REQUIRE(ctx.sourceFiles.empty());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 2: Находит только поддерживаемые расширения
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("ScanCommand: фильтрация по расширению", "[scan]") {
    SECTION("директория только с .cpp и .h и .hpp — все три найдены") {
        TempDir dir;
        dir.writeFile("main.cpp",   "int main() {}");
        dir.writeFile("utils.h",    "#pragma once");
        dir.writeFile("helper.hpp", "// helper");
        ScanCommand cmd;
        ProjectContext ctx;
        ctx.projectRoot = dir.path();
        cmd.execute(ctx);
        REQUIRE(ctx.sourceFiles.size() == 3);
        bool found = std::any_of(ctx.sourceFiles.begin(), ctx.sourceFiles.end(),
            [](const std::string& p){ return p.find("main.cpp") != std::string::npos; });
        REQUIRE(found);
    }

    SECTION("не-cpp файлы (.md, .json, .txt) игнорируются") {
        TempDir dir;
        dir.writeFile("readme.md",   "# Readme");
        dir.writeFile("config.json", "{}");
        dir.writeFile("data.txt",    "text");
        dir.writeFile("source.cpp",  "// cpp");
        ScanCommand cmd;
        ProjectContext ctx;
        ctx.projectRoot = dir.path();
        cmd.execute(ctx);
        REQUIRE(ctx.sourceFiles.size() == 1);
        REQUIRE(ctx.sourceFiles[0].find("source.cpp") != std::string::npos);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 3: Рекурсивный обход вложенных директорий
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("ScanCommand: рекурсивный обход", "[scan]") {
    TempDir dir;
    namespace fs = std::filesystem;
    fs::create_directories(dir.path() + "/sub/deep");

    { std::ofstream(dir.path() + "/top.cpp")         << ""; }
    { std::ofstream(dir.path() + "/sub/mid.h")       << ""; }
    { std::ofstream(dir.path() + "/sub/deep/bot.hpp")<< ""; }

    ScanCommand cmd;
    ProjectContext ctx;
    ctx.projectRoot = dir.path();
    cmd.execute(ctx);

    SECTION("все 3 файла из вложенных папок обнаружены") {
        REQUIRE(ctx.sourceFiles.size() == 3);
    }

    SECTION("файл из глубокой вложенности найден") {
        bool found = std::any_of(ctx.sourceFiles.begin(), ctx.sourceFiles.end(),
            [](const std::string& p){ return p.find("bot.hpp") != std::string::npos; });
        REQUIRE(found);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 4: Повторный запуск сбрасывает предыдущий список
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("ScanCommand: повторное выполнение обновляет список", "[scan]") {
    TempDir dir1;
    dir1.writeFile("a.cpp", "");
    dir1.writeFile("b.cpp", "");

    TempDir dir2;
    dir2.writeFile("x.h", "");

    ScanCommand cmd;
    ProjectContext ctx;

    ctx.projectRoot = dir1.path();
    cmd.execute(ctx);
    REQUIRE(ctx.sourceFiles.size() == 2);

    ctx.projectRoot = dir2.path();
    cmd.execute(ctx);

    SECTION("после второго запуска в списке только 1 файл из dir2") {
        REQUIRE(ctx.sourceFiles.size() == 1);
    }

    SECTION("файлы из первого запуска не присутствуют в результате") {
        bool hasA = std::any_of(ctx.sourceFiles.begin(), ctx.sourceFiles.end(),
            [](const std::string& p){ return p.find("a.cpp") != std::string::npos; });
        REQUIRE(!hasA);
    }
}
