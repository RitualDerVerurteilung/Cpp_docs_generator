#include "core/Application.h"
#include "core/ProjectContext.h"

#include "command/ICommand.h"
#include "command/ScanCommand.h"
#include "command/ParseCommand.h"
#include "command/GenerateHtmlCommand.h"
#include "command/CoverageCommand.h"

#include "parser/ParserFactory.h"

#include "comment/DoxygenStrategy.h"
#include "comment/TripleSlashStrategy.h"

#include "utils/Logger.h"

#include <iostream>
#include <memory>
#include <vector>
#include <string>

void Application::printUsage(const char* programName) const {
    std::cout <<
        "Usage:\n"
        "  " << programName << " <project_dir> [output_dir] [--strategy doxygen|triple]\n"
        "\n"
        "Arguments:\n"
        "  project_dir   Path to the C++ project to document (required)\n"
        "  output_dir    Directory for the generated HTML (default: ./docs)\n"
        "  --strategy    Comment style: 'doxygen' (default) or 'triple'\n"
        "\n"
        "Example:\n"
        "  " << programName << " /home/user/myproject ./docs --strategy doxygen\n";
}

int Application::run(int argc, char* argv[]) {
    // ---- Разбор аргументов -----------------------------------------------
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    std::string projectRoot = argv[1];
    std::string outputDir   = "./docs";
    std::string strategy    = "doxygen";

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--strategy" && i + 1 < argc) {
            strategy = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else if (arg[0] != '-') {
            outputDir = arg;
        } else {
            Logger::error("Unknown argument: " + arg);
            printUsage(argv[0]);
            return 1;
        }
    }

    // ---- Выбор стратегии комментариев (паттерн Стратегия) ----------------
    std::shared_ptr<ICommentStrategy> commentStrategy;
    if (strategy == "triple") {
        commentStrategy = std::make_shared<TripleSlashStrategy>();
        Logger::info("Comment strategy: triple-slash (///)");
    } else {
        commentStrategy = std::make_shared<DoxygenStrategy>();
        Logger::info("Comment strategy: Doxygen/Javadoc (/** */)");
    }

    // ---- Фабрика парсеров (паттерн Фабричный метод) ----------------------
    auto factory = std::make_shared<CppParserFactory>(commentStrategy);

    // ---- Контекст --------------------------------------------------------
    ProjectContext ctx;
    ctx.projectRoot = projectRoot;
    ctx.outputDir   = outputDir;

    // ---- Цепочка команд (паттерн Команда) --------------------------------
    std::vector<std::unique_ptr<ICommand>> pipeline;
    pipeline.push_back(std::make_unique<ScanCommand>());
    pipeline.push_back(std::make_unique<ParseCommand>(factory));
    pipeline.push_back(std::make_unique<GenerateHtmlCommand>());
    pipeline.push_back(std::make_unique<CoverageCommand>());

    // ---- Выполнение ------------------------------------------------------
    Logger::info("DocGenerator starting...");
    Logger::info("Project root : " + projectRoot);
    Logger::info("Output dir   : " + outputDir);

    for (auto& cmd : pipeline) {
        cmd->execute(ctx);
    }

    Logger::info("Done.");
    return 0;
}
