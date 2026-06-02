#include "command/GenerateHtmlCommand.h"
#include "utils/HtmlGenerator.h"
#include "utils/Logger.h"
#include <filesystem>

namespace fs = std::filesystem;

void GenerateHtmlCommand::execute(ProjectContext& ctx) {
    // Создать выходную директорию, если её нет
    if (!fs::exists(ctx.outputDir)) {
        std::error_code ec;
        fs::create_directories(ctx.outputDir, ec);
        if (ec) {
            Logger::error("Cannot create output directory: " + ctx.outputDir +
                          " — " + ec.message());
            return;
        }
    }

    std::string outputPath = ctx.outputDir + "/index.html";
    HtmlGenerator::generate(ctx.model, outputPath);
    Logger::info("HTML documentation written to: " + outputPath);
}
