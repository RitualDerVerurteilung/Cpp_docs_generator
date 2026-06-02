#pragma once
#include "DocumentationNode.h"
#include "ClassNode.h"
#include "FunctionNode.h"
#include <vector>
#include <string>

/// @brief Представляет один исходный файл и все найденные в нём сущности.
struct FileNode : public DocumentationNode {
    std::string path;                  ///< Полный путь к файлу
    std::vector<ClassNode>    classes;  ///< Классы/структуры файла
    std::vector<FunctionNode> functions;///< Свободные функции файла
};
