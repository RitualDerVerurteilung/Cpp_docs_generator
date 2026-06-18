/**
 * Сценарий 4: Расширяемость через Фабричный метод
 *
 * Демонстрирует, что добавление поддержки нового «языка» не требует
 * изменения клиентского кода (ParseCommand): достаточно новой фабрики.
 */
#include <catch2/catch_test_macros.hpp>
#include "parser/ParserFactory.h"
#include "parser/IFileParser.h"
#include "model/ProjectModel.h"
#include "comment/DoxygenStrategy.h"
#include "core/ProjectContext.h"
#include "command/ParseCommand.h"
#include <memory>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

// ─────────────────────────────────────────────────────────────────────────────
// Заглушка «нового языка»: парсер для .fake файлов
// ─────────────────────────────────────────────────────────────────────────────
class FakeLanguageParser : public IFileParser {
public:
    void parse(const std::string& filePath, ProjectModel& model) override {
        FileNode f;
        f.name       = fs::path(filePath).filename().string();
        f.path       = filePath;
        ClassNode c;
        c.name       = "FakeClass";
        c.documented = true;
        c.brief      = "Сущность из нового языка";
        f.classes.push_back(c);
        model.addFile(std::move(f));
    }
};

class FakeLanguageFactory : public ParserFactory {
public:
    std::unique_ptr<IFileParser> createParser(const std::string& ext) override {
        if (ext == ".fake") return std::make_unique<FakeLanguageParser>();
        return nullptr;
    }
};

// ─────────────────────────────────────────────────────────────────────────────

SCENARIO("Фабричный метод позволяет добавить новый язык без изменения команды",
         "[scenario4]") {

    GIVEN("фабрика нового языка (.fake) зарегистрирована") {
        auto factory = std::make_shared<FakeLanguageFactory>();

        AND_GIVEN("в контексте есть .fake файл") {
            fs::path tmpFile = fs::temp_directory_path() / "module.fake";
            { std::ofstream(tmpFile) << "fake content"; }

            ProjectContext ctx;
            ctx.projectRoot = fs::temp_directory_path().string();
            ctx.sourceFiles = { tmpFile.string() };

            WHEN("ParseCommand использует FakeLanguageFactory") {
                ParseCommand cmd(factory);
                cmd.execute(ctx);

                THEN("модель содержит ровно один файл") {
                    REQUIRE(ctx.model.files.size() == 1);
                }

                THEN("класс FakeClass обнаружен в модели") {
                    REQUIRE(ctx.model.files[0].classes[0].name == "FakeClass");
                }

                THEN("класс помечен как задокументированный") {
                    REQUIRE(ctx.model.files[0].classes[0].documented == true);
                }

                THEN("ParseCommand не знал о '.fake' — расширение прозрачно (OCP)") {
                    REQUIRE(ctx.model.files[0].classes[0].brief.find("нового языка")
                            != std::string::npos);
                }
            }
            fs::remove(tmpFile);
        }
    }

    GIVEN("CppParserFactory не обрабатывает .fake файлы") {
        auto factory = std::make_shared<CppParserFactory>(
            std::make_shared<DoxygenStrategy>()
        );

        WHEN("запрашивается парсер для .fake") {
            auto parser = factory->createParser(".fake");

            THEN("возвращается nullptr — расширение не поддерживается") {
                REQUIRE(parser == nullptr);
            }
        }

        WHEN("запрашивается парсер для .cpp") {
            auto parser = factory->createParser(".cpp");

            THEN("парсер создаётся успешно") {
                REQUIRE(parser != nullptr);
            }
        }
    }
}
