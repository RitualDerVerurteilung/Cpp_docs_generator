#include "command/ScanCommand.h"
#include "utils/Logger.h"
#include <filesystem>
#include <set>

namespace fs = std::filesystem;

void ScanCommand::execute(ProjectContext& ctx) {
    Logger::info("Scanning: " + ctx.projectRoot);

    if (!fs::exists(ctx.projectRoot) || !fs::is_directory(ctx.projectRoot)) {
        Logger::error("Path does not exist or is not a directory: " + ctx.projectRoot);
        return;
    }

    static const std::set<std::string> supported = {
        ".cpp", ".cxx", ".cc", ".h", ".hpp"
    };

    ctx.sourceFiles.clear();

    for (const auto& entry : fs::recursive_directory_iterator(
             ctx.projectRoot,
             fs::directory_options::skip_permission_denied))
    {
        if (!entry.is_regular_file()) continue;
        std::string ext = entry.path().extension().string();
        if (supported.count(ext)) {
            ctx.sourceFiles.push_back(entry.path().string());
        }
    }

    Logger::info("Found " + std::to_string(ctx.sourceFiles.size()) + " source file(s).");
}
