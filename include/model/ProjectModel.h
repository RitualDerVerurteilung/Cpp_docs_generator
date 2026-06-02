#pragma once
#include "FileNode.h"
#include <vector>

/// @brief Общая модель проекта — агрегирует все файлы, прошедшие разбор.
class ProjectModel {
public:
    std::vector<FileNode> files;

    void addFile(FileNode file);
    void clear();
};
