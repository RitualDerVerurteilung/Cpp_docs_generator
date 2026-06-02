#include "model/ProjectModel.h"

void ProjectModel::addFile(FileNode file) {
    files.push_back(std::move(file));
}

void ProjectModel::clear() {
    files.clear();
}
