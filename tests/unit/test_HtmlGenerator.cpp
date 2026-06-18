/**
 * Мини-программа: unit-тесты для HtmlGenerator
 *
 * Тестирует генерацию HTML-документации: структуру документа,
 * наличие имён сущностей, brief-описаний и экранирование спецсимволов.
 */
#include <catch2/catch_test_macros.hpp>
#include "TestHelper.h"
#include "utils/HtmlGenerator.h"
#include <filesystem>

using namespace TestHelper;
namespace fs = std::filesystem;

// ─────────────────────────────────────────────────────────────────────────────
// Тест 1: Генерация для пустой модели — базовая структура HTML
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("HtmlGenerator: базовая структура HTML", "[html]") {
    TempDir dir;
    std::string path = dir.path() + "/index.html";
    ProjectModel m;
    HtmlGenerator::generate(m, path);

    SECTION("файл создаётся на диске") {
        REQUIRE(fs::exists(path));
    }

    SECTION("файл не пустой") {
        REQUIRE(fs::file_size(path) > 0);
    }

    SECTION("файл содержит корректный DOCTYPE") {
        std::string html = readFile(path);
        REQUIRE(html.find("<!DOCTYPE html>") != std::string::npos);
    }

    SECTION("файл содержит закрывающий тег </html>") {
        std::string html = readFile(path);
        REQUIRE(html.find("</html>") != std::string::npos);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 2: Имена файлов, классов и функций отображаются в HTML
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("HtmlGenerator: имена сущностей присутствуют в HTML", "[html]") {
    SECTION("имя файла присутствует в HTML") {
        TempDir dir;
        std::string path = dir.path() + "/index.html";
        ProjectModel m;
        m.addFile(makeFileNode("my_module.h"));
        HtmlGenerator::generate(m, path);
        std::string html = readFile(path);
        REQUIRE(html.find("my_module.h") != std::string::npos);
    }

    SECTION("имя класса и brief присутствуют в HTML") {
        TempDir dir;
        std::string path = dir.path() + "/index.html";
        ProjectModel m;
        FileNode f = makeFileNode("engine.h");
        f.classes.push_back(makeClass("RenderEngine", true, "Движок рендеринга 3D-сцен"));
        m.addFile(f);
        HtmlGenerator::generate(m, path);
        std::string html = readFile(path);
        REQUIRE(html.find("RenderEngine") != std::string::npos);
        REQUIRE(html.find("Движок рендеринга 3D-сцен") != std::string::npos);
    }

    SECTION("имя функции и brief присутствуют в HTML") {
        TempDir dir;
        std::string path = dir.path() + "/index.html";
        ProjectModel m;
        FileNode f = makeFileNode("math.h");
        f.functions.push_back(makeFunc("computeFFT", true, "std::vector<double>",
                                       "Вычислить быстрое преобразование Фурье"));
        m.addFile(f);
        HtmlGenerator::generate(m, path);
        std::string html = readFile(path);
        REQUIRE(html.find("computeFFT") != std::string::npos);
        REQUIRE(html.find("Вычислить быстрое преобразование Фурье") != std::string::npos);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 3: Экранирование HTML-спецсимволов
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("HtmlGenerator: экранирование HTML-спецсимволов", "[html]") {
    TempDir dir;
    std::string path = dir.path() + "/index.html";
    ProjectModel m;
    FileNode f = makeFileNode("tmpl.h");
    FunctionNode fn = makeFunc("compare", true, "bool",
                               "Сравнить значения a < b && c > d");
    f.functions.push_back(fn);
    m.addFile(f);
    HtmlGenerator::generate(m, path);
    std::string html = readFile(path);

    SECTION("символ < экранируется как &lt;") {
        REQUIRE(html.find("&lt;") != std::string::npos);
    }

    SECTION("символ > экранируется как &gt;") {
        REQUIRE(html.find("&gt;") != std::string::npos);
    }

    SECTION("символ & экранируется как &amp;") {
        REQUIRE(html.find("&amp;") != std::string::npos);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 4: Устойчивость к некорректному пути и повторная генерация
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("HtmlGenerator: устойчивость и повторная генерация", "[html]") {
    SECTION("запись в несуществующую директорию не бросает исключений") {
        ProjectModel m;
        REQUIRE_NOTHROW(
            HtmlGenerator::generate(m, "/nonexistent_dir_xyz/index.html")
        );
    }

    SECTION("повторная генерация перезаписывает файл без ошибок") {
        TempDir dir;
        std::string path = dir.path() + "/index.html";
        ProjectModel m;
        HtmlGenerator::generate(m, path);

        // Вторая генерация с другим содержимым
        FileNode f = makeFileNode("new.h");
        f.classes.push_back(makeClass("NewClass", true, "Новый класс"));
        m.addFile(f);
        REQUIRE_NOTHROW(HtmlGenerator::generate(m, path));

        std::string html = readFile(path);
        REQUIRE(html.find("NewClass") != std::string::npos);
    }
}
