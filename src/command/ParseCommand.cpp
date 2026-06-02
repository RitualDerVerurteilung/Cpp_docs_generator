#include "command/ParseCommand.h"
#include "utils/Logger.h"
#include <filesystem>

namespace fs = std::filesystem;

ParseCommand::ParseCommand(std::shared_ptr<ParserFactory> factory)
    : m_factory(std::move(factory)) {}

void ParseCommand::execute(ProjectContext& ctx) {
    Logger::info("Parsing " + std::to_string(ctx.sourceFiles.size()) + " file(s)...");
    ctx.model.clear();

    for (const auto& filePath : ctx.sourceFiles) {
        std::string ext = fs::path(filePath).extension().string();
        auto parser = m_factory->createParser(ext);
        if (parser) {
            parser->parse(filePath, ctx.model);
        } else {
            Logger::error("No parser for extension: " + ext);
        }
    }

    Logger::info("Parsing complete. Files in model: " +
                 std::to_string(ctx.model.files.size()));
}
